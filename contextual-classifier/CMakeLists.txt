# Include directories for the entire project
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/Include)
include_directories(${CMAKE_BINARY_DIR}/modula/CoreModules/Include)
include_directories(${CMAKE_SOURCE_DIR}/modula/Components/Include)
include_directories(${CMAKE_SOURCE_DIR}/modula/Common/Include)
include_directories(${CMAKE_SOURCE_DIR}/modula/CoreModules/Include)
include_directories(${CMAKE_SOURCE_DIR}/extensions/Include)
include_directories(${CMAKE_SOURCE_DIR}/resource-tuner/core/Include)
include_directories(${CMAKE_SOURCE_DIR}/resource-tuner/signals/Include/)
include_directories(${CMAKE_SOURCE_DIR}/resource-tuner/dbus-modules/Include/)

# Single shared library that contains parser + classifier + netlink glue
add_library(ContextualClassifier SHARED
    ContextualClassifier.cpp
    NetLinkComm.cpp
)

set_target_properties(ContextualClassifier PROPERTIES
    VERSION 1.0.0
    SOVERSION 1
)

target_include_directories(ContextualClassifier PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include)

# floret detection and USE_FLORET macro using pkg-config
option(ENABLE_FLORET "Build ML inference with floret support" OFF)

set(FLORET_FOUND FALSE)
set(FLORET_LIBRARIES "")
set(FLORET_INCLUDE_DIRS "")
set(CLASSIFIER_MODEL_ARTIFACT
    ${CMAKE_CURRENT_BINARY_DIR}/floret_model_supervised.bin)

if(ENABLE_FLORET)
    # Use pkg-config to find floret
    pkg_check_modules(PC_FLORET REQUIRED floret)
    set(FLORET_FOUND TRUE)
    set(FLORET_LIBRARIES ${PC_FLORET_LIBRARIES})
    set(FLORET_INCLUDE_DIRS ${PC_FLORET_INCLUDE_DIRS})
endif()

if(FLORET_FOUND)
    message(STATUS "floret found via pkg-config, building MLInference with USE_FLORET=1")
    add_definitions(-DUSE_FLORET=1)

    # Define the ML inference library that actually uses FLORET
    add_library(ml_inference_lib SHARED
        FeatureExtractor.cpp
        FeaturePruner.cpp
        MLInference.cpp
    )

    set_target_properties(ml_inference_lib PROPERTIES
        VERSION 1.0.0
        SOVERSION 1
    )

    target_link_libraries(ml_inference_lib PRIVATE ${FLORET_LIBRARIES})
    target_link_libraries(ContextualClassifier PRIVATE ml_inference_lib)
    target_link_libraries(ContextualClassifier PRIVATE RestuneCore)

    target_include_directories(ml_inference_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include)
    target_include_directories(ml_inference_lib PRIVATE ${FLORET_INCLUDE_DIRS})

    find_package(PythonInterp REQUIRED)

    set(CLASSIFIER_TRAINING_SCRIPT
        ${CMAKE_CURRENT_SOURCE_DIR}/Training/Scripts/0.Final_Train_Valid_Test.py)
    set(CLASSIFIER_TRAINING_CORPUS
        ${CMAKE_CURRENT_SOURCE_DIR}/Training/Corpus/corpus_1006_dataset.csv)
    set(CLASSIFIER_TRAINING_WORKDIR
        ${CMAKE_CURRENT_BINARY_DIR}/Training)
    set(CLASSIFIER_TRAINING_MODEL
        ${CLASSIFIER_TRAINING_WORKDIR}/supervised/learn_browsers/model_ov15_ep150_di60_no_ngrams.bin)

    add_custom_command(
        OUTPUT ${CLASSIFIER_MODEL_ARTIFACT}
        COMMAND ${CMAKE_COMMAND} -E make_directory
                ${CLASSIFIER_TRAINING_WORKDIR}/Corpus
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CLASSIFIER_TRAINING_CORPUS}
                ${CLASSIFIER_TRAINING_WORKDIR}/Corpus/corpus_1006_dataset.csv
        COMMAND ${CMAKE_COMMAND} -E env
                PYTHONHASHSEED=0
                ${PYTHON_EXECUTABLE}
                ${CLASSIFIER_TRAINING_SCRIPT}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CLASSIFIER_TRAINING_MODEL}
                ${CLASSIFIER_MODEL_ARTIFACT}
        DEPENDS
                ${CLASSIFIER_TRAINING_SCRIPT}
                ${CLASSIFIER_TRAINING_CORPUS}
        WORKING_DIRECTORY ${CLASSIFIER_TRAINING_WORKDIR}
        COMMENT "Training contextual classifier model"
        VERBATIM
    )

    add_custom_target(classifier_model ALL
        DEPENDS ${CLASSIFIER_MODEL_ARTIFACT})
    add_dependencies(ContextualClassifier classifier_model)

else()
    message(STATUS "floret not found via pkg-config or ENABLE_FLORET=OFF — falling back to base Inference only")
endif()

# Installation rules
install(TARGETS ContextualClassifier DESTINATION ${CMAKE_INSTALL_LIBDIR})
if(FLORET_FOUND)
    install(TARGETS ml_inference_lib DESTINATION ${CMAKE_INSTALL_LIBDIR})
    install(
        FILES ${CLASSIFIER_MODEL_ARTIFACT}
        DESTINATION ${URM_DATA_DIR}/classifier
    )
endif()

install(
  DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/Configs/
  DESTINATION ${URM_DATA_DIR}/classifier/
  FILES_MATCHING
  PATTERN "*.txt"
  PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
)
