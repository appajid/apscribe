add_test(NAME app_version_consistency
	COMMAND "${CMAKE_COMMAND}" -DSCRIBUS_ROOT=${CMAKE_SOURCE_DIR}
		-P "${CMAKE_SOURCE_DIR}/ci/portable/check_app_version.cmake")
set_tests_properties(app_version_consistency PROPERTIES LABELS "versioning;packaging")

include_directories(
${CMAKE_SOURCE_DIR}
${CMAKE_SOURCE_DIR}/scribus
${FREETYPE_INCLUDE_DIRS}
${SCRIBUS_AUTOGEN_INCLUDE_PATH}
..
)

set(SCRIBUS_TEST_SOURCES
runtests.cpp
#testIndex.cpp
testStoryText.cpp
testTableParagraphStyle.cpp
testDocumentZoom.cpp
testStyleCleanup.cpp
testStyleSettings.cpp
testTOCAlignment.cpp
testSLALoadValidation.cpp
testWorkspaceVerification.cpp
testEpubRealWorkflow.cpp
testScriptShaping.cpp
)

set(SCRIBUS_TESTS_LIB "scribus_tests_lib")
add_library(${SCRIBUS_TESTS_LIB} STATIC ${SCRIBUS_TEST_SOURCES})
target_link_libraries(${SCRIBUS_TESTS_LIB} PRIVATE Qt6::Test Qt6::Widgets)
# Propagate to the linked app, including MSVC's hand-maintained config path.
target_compile_definitions(${SCRIBUS_TESTS_LIB} PUBLIC WITH_TESTS=1)
target_include_directories(${SCRIBUS_TESTS_LIB} PRIVATE
	"${CMAKE_CURRENT_BINARY_DIR}/../third_party/Qt-Advanced-Docking-System/src")
set_target_properties(${SCRIBUS_TESTS_LIB} PROPERTIES
	AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/../ui;${CMAKE_CURRENT_SOURCE_DIR}/../ui/preferences")


# This is a convenience library that for linkage purposes is part of Scribus's
# main API.
set_target_properties(${SCRIBUS_TESTS_LIB}
  PROPERTIES
  COMPILE_FLAGS -DCOMPILE_SCRIBUS_MAIN_APP
  )


# Regular unit tests below.
#
# These tests are built as standalone executables and are run using "make test"
#

set(TESTS_LIBRARIES Qt6::Test Qt6::Core)

add_executable(inspectorstacktests inspectorstacktests.cpp ../ui/widgets/stacked_container.cpp)
target_link_libraries(inspectorstacktests Qt6::Test Qt6::Widgets)
add_test(NAME inspectorstacktests COMMAND inspectorstacktests)
set_tests_properties(inspectorstacktests PROPERTIES
	LABELS "ui;inspector" ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Regular-expression matching used by Find; kept independent of document UI.
add_executable(regexsearchtests regexsearchtests.cpp ../regexsearch.cpp)
target_link_libraries(regexsearchtests Qt6::Test Qt6::Core)
add_test(NAME regexsearchtests COMMAND regexsearchtests)
set_tests_properties(regexsearchtests PROPERTIES LABELS "find;regex")

add_executable(searchquerypresetstests searchquerypresetstests.cpp ../searchquerypresets.cpp)
target_link_libraries(searchquerypresetstests Qt6::Test Qt6::Core)
add_test(NAME searchquerypresetstests COMMAND searchquerypresetstests)
set_tests_properties(searchquerypresetstests PROPERTIES LABELS "find;regex;presets")

add_executable(wheelzoomaccumulatortests wheelzoomaccumulatortests.cpp ../wheelzoomaccumulator.cpp)
target_link_libraries(wheelzoomaccumulatortests Qt6::Test Qt6::Core)
add_test(NAME wheelzoomaccumulatortests COMMAND wheelzoomaccumulatortests)
set_tests_properties(wheelzoomaccumulatortests PROPERTIES LABELS "ui;zoom;input")

# Ordered, inheritable GREP rules are stored on paragraph styles. Rendering
# applies them in a later slice; these tests cover the data and match model.
add_executable(grepstylerulestests grepstylerulestests.cpp ../grepstylerules.cpp ../regexsearch.cpp)
target_link_libraries(grepstylerulestests Qt6::Test Qt6::Core)
add_test(NAME grepstylerulestests COMMAND grepstylerulestests)
set_tests_properties(grepstylerulestests PROPERTIES LABELS "find;regex;grep-styles")

add_executable(grepstyleeditortests grepstyleeditortests.cpp ../ui/grepstyleeditor.cpp ../grepstylerules.cpp ../regexsearch.cpp)
target_link_libraries(grepstyleeditortests Qt6::Test Qt6::Widgets)
add_test(NAME grepstyleeditortests COMMAND grepstyleeditortests)
set_tests_properties(grepstyleeditortests PROPERTIES
	LABELS "grep-styles;ui"
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(stylecomboitemstests stylecomboitemstests.cpp)
target_link_libraries(stylecomboitemstests Qt6::Test Qt6::Widgets)
add_test(NAME stylecomboitemstests COMMAND stylecomboitemstests)
set_tests_properties(stylecomboitemstests PROPERTIES
	LABELS "styles;ui;accessibility"
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(recoveryfilestests recoveryfilestests.cpp)
target_link_libraries(recoveryfilestests Qt6::Test Qt6::Core)
add_test(NAME recoveryfilestests COMMAND recoveryfilestests)
set_tests_properties(recoveryfilestests PROPERTIES LABELS "startup;recovery")

add_executable(workspacepartitiontests workspacepartitiontests.cpp)
target_link_libraries(workspacepartitiontests Qt6::Test Qt6::Core)
add_test(NAME workspacepartitiontests COMMAND workspacepartitiontests)
set_tests_properties(workspacepartitiontests PROPERTIES LABELS "workspace;test-coverage")

# Phase 7 starts with an isolated reflowable EPUB package writer. Reading
# order extraction and the application export command are separate slices.
add_library(epub_test_icu INTERFACE)
target_include_directories(epub_test_icu INTERFACE ${ICU_INCLUDE_DIRS})
target_link_directories(epub_test_icu INTERFACE ${ICU_LIBRARY_DIRS})
target_link_libraries(epub_test_icu INTERFACE ${ICU_LIBRARIES})
add_executable(epubexporttests epubexporttests.cpp ../epubexport.cpp)
add_executable(epubpsdtests epubpsdtests.cpp)
target_link_libraries(epubpsdtests Qt6::Test Qt6::Core Qt6::Gui ${ZLIB_LIBRARIES})
add_test(NAME epubpsdtests COMMAND epubpsdtests)
set_tests_properties(epubpsdtests PROPERTIES LABELS "phase-7;epub-export;images;psd")
target_link_libraries(epubexporttests Qt6::Test Qt6::Core Qt6::Gui scribus_zip_lib ${ZLIB_LIBRARIES} ${FREETYPE_LIBRARIES} epub_test_icu)
add_test(NAME epubexporttests COMMAND epubexporttests)
set_tests_properties(epubexporttests PROPERTIES LABELS "phase-7;epub-export")
add_test(NAME epub_fixed_layout
	COMMAND epubexporttests fixedLayoutPackage fixedLayoutGuards fixedLayoutFontFeatures fixedLayoutPaths fixedLayoutTextSpacing fixedLayoutTabs fixedLayoutTabLeaders fixedLayoutOutputSafety fixedLayoutFontConsent fixedLayoutIdentifierNamespaces fixedLayoutAffineMath fixedLayoutClips fixedLayoutContinuity fixedLayoutLinkAnchors)
set_tests_properties(epub_fixed_layout PROPERTIES LABELS "phase-7;epub-export;fixed-layout" TIMEOUT 120)

# Explicit, opt-in real-font acceptance. No download, font installation or
# silently skipped check in ordinary builds; see ci/README.md for pinned assets.
set(APSCRIBE_EPUB_REAL_FONT_DIR "" CACHE PATH "Prepared Source Serif 4 acceptance fixtures")
if(APSCRIBE_EPUB_REAL_FONT_DIR)
	if(NOT IS_ABSOLUTE "${APSCRIBE_EPUB_REAL_FONT_DIR}" OR NOT EXISTS "${APSCRIBE_EPUB_REAL_FONT_DIR}/LICENSE.md")
		message(FATAL_ERROR "APSCRIBE_EPUB_REAL_FONT_DIR must be an absolute prepared fixture directory with LICENSE.md")
	endif()
	add_executable(epubrealfonttests epubrealfonttests.cpp ../epubexport.cpp)
	target_link_libraries(epubrealfonttests Qt6::Test Qt6::Core Qt6::Gui scribus_zip_lib ${ZLIB_LIBRARIES} ${FREETYPE_LIBRARIES} epub_test_icu)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/output-epub_real_fonts")
	add_test(NAME epub_real_fonts COMMAND epubrealfonttests)
	set_tests_properties(epub_real_fonts PROPERTIES
		ENVIRONMENT "APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR};APSCRIBE_EPUB_REAL_FONT_OUTPUT=${CMAKE_CURRENT_BINARY_DIR}/output-epub_real_fonts"
		LABELS "phase-7;epub-export;fonts;acceptance" TIMEOUT 60 RUN_SERIAL TRUE)
endif()

set(APSCRIBE_EPUB_SCRIPT_FONT_DIR "" CACHE PATH "Prepared pinned Noto Telugu/Arabic reader fixtures")
if(APSCRIBE_EPUB_SCRIPT_FONT_DIR)
	if(NOT IS_ABSOLUTE "${APSCRIBE_EPUB_SCRIPT_FONT_DIR}" OR NOT EXISTS "${APSCRIBE_EPUB_SCRIPT_FONT_DIR}/telugu/OFL.txt" OR NOT EXISTS "${APSCRIBE_EPUB_SCRIPT_FONT_DIR}/arabic/OFL.txt")
		message(FATAL_ERROR "APSCRIBE_EPUB_SCRIPT_FONT_DIR must contain prepared telugu/arabic font and OFL files")
	endif()
	add_executable(epubscriptreadertests epubscriptreadertests.cpp ../epubexport.cpp)
	target_link_libraries(epubscriptreadertests Qt6::Test Qt6::Core Qt6::Gui scribus_zip_lib ${ZLIB_LIBRARIES} ${FREETYPE_LIBRARIES} epub_test_icu)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/output-epub_script_reader")
	add_test(NAME epub_script_reader_proofs COMMAND epubscriptreadertests)
	set_tests_properties(epub_script_reader_proofs PROPERTIES
		ENVIRONMENT "APSCRIBE_EPUB_SCRIPT_FONT_DIR=${APSCRIBE_EPUB_SCRIPT_FONT_DIR};APSCRIBE_EPUB_SCRIPT_OUTPUT=${CMAKE_CURRENT_BINARY_DIR}/output-epub_script_reader"
		LABELS "phase-7;epub-export;fonts;acceptance" TIMEOUT 60 RUN_SERIAL TRUE)
endif()

add_executable(epubfonttests epubfonttests.cpp)
target_link_libraries(epubfonttests Qt6::Test Qt6::Core)
add_test(NAME epubfonttests COMMAND epubfonttests)
set_tests_properties(epubfonttests PROPERTIES LABELS "phase-7;epub-export;fonts")

add_executable(epubfontpaneltests epubfontpaneltests.cpp ../epubexport.cpp)
target_link_libraries(epubfontpaneltests Qt6::Test Qt6::Core Qt6::Gui Qt6::Widgets scribus_zip_lib ${ZLIB_LIBRARIES} ${FREETYPE_LIBRARIES} epub_test_icu)
add_test(NAME epubfontpaneltests COMMAND epubfontpaneltests)
set_tests_properties(epubfontpaneltests PROPERTIES
	LABELS "phase-7;epub-export;fonts;ui"
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(epubreadingordertests epubreadingordertests.cpp ../epubreadingorder.cpp)
target_link_libraries(epubreadingordertests Qt6::Test Qt6::Core)
add_test(NAME epubreadingordertests COMMAND epubreadingordertests)
set_tests_properties(epubreadingordertests PROPERTIES LABELS "phase-7;epub-reading-order")

add_executable(epubexportpresetstests epubexportpresetstests.cpp)
target_link_libraries(epubexportpresetstests Qt6::Test Qt6::Core)
add_test(NAME epubexportpresetstests COMMAND epubexportpresetstests)
set_tests_properties(epubexportpresetstests PROPERTIES LABELS "phase-7;epub-export;presets")

add_executable(epubreadingorderdialogtests epubreadingorderdialogtests.cpp ../ui/epubreadingorderdialog.cpp)
target_link_libraries(epubreadingorderdialogtests Qt6::Test Qt6::Widgets)
add_test(NAME epubreadingorderdialogtests COMMAND epubreadingorderdialogtests)
set_tests_properties(epubreadingorderdialogtests PROPERTIES
	LABELS "phase-7;epub-reading-order;ui"
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(epubexportresultdialogtests epubexportresultdialogtests.cpp ../ui/epubexportresultdialog.cpp)
target_link_libraries(epubexportresultdialogtests Qt6::Test Qt6::Widgets)
add_test(NAME epubexportresultdialogtests COMMAND epubexportresultdialogtests)
set_tests_properties(epubexportresultdialogtests PROPERTIES
	LABELS "phase-7;epub-export;ui"
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Native INDD read-only inspection; this target does not register a file importer.
add_executable(inddprobetests
	inddprobetests.cpp
	../plugins/import/indd/inddprobe.cpp
	../plugins/import/indd/inddblockdiff.cpp
	../plugins/import/indd/inddrecordprobe.cpp
	../plugins/import/indd/inddmetadata.cpp
	../plugins/import/indd/inddinspection.cpp
	../plugins/import/indd/inddpreview.cpp)
target_link_libraries(inddprobetests Qt6::Test Qt6::Core Qt6::Gui)
add_test(NAME inddprobetests COMMAND inddprobetests)
set_tests_properties(inddprobetests PROPERTIES LABELS "phase-6;indd-probe;indd-metadata;indd-preview;indd-inspection;indd-block-diff;indd-record-probe")

# The startup and first-run splash use these same light/dark raster assets.
add_executable(splashartworktests splashartworktests.cpp)
target_link_libraries(splashartworktests Qt6::Test Qt6::Gui)
target_compile_definitions(splashartworktests PRIVATE
	SPLASH_ARTWORK_DIR="${CMAKE_SOURCE_DIR}/resources/iconsets/1_7_0/images")
add_test(NAME splashartworktests COMMAND splashartworktests)
set_tests_properties(splashartworktests PROPERTIES LABELS "ui;splash")

# Unit tests for anchored-object positioning and wrap geometry
set(ANCHORPOSITIONTESTS_SOURCES anchorpositiontests.cpp ../anchorposition.cpp)
add_executable(anchorpositiontests ${ANCHORPOSITIONTESTS_SOURCES})
target_link_libraries(anchorpositiontests ${TESTS_LIBRARIES} Qt6::Gui)
target_compile_definitions(anchorpositiontests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME anchorpositiontests COMMAND anchorpositiontests)
set_tests_properties(anchorpositiontests PROPERTIES LABELS "anchored-objects;phase-3")

# Unit tests for CellArea
set(CELLAREATESTS_SOURCES cellareatests.cpp ../cellarea.cpp)
add_executable(cellareatests ${CELLAREATESTS_SOURCES})
target_link_libraries(cellareatests ${TESTS_LIBRARIES})
add_test(NAME cellareatests COMMAND cellareatests)

# Unit tests for Quick Actions discovery and execution
set(ACTIONSEARCHTESTS_SOURCES actionsearchtests.cpp ../actionsearch.cpp)
add_executable(actionsearchtests ${ACTIONSEARCHTESTS_SOURCES})
target_link_libraries(actionsearchtests Qt6::Test Qt6::Core Qt6::Gui Qt6::Widgets)
target_compile_definitions(actionsearchtests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME actionsearchtests COMMAND actionsearchtests)
set_tests_properties(actionsearchtests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Unit tests for Quick Apply style discovery, filtering and ranking
set(STYLEQUICKAPPLYTESTS_SOURCES stylequickapplytests.cpp ../stylequickapplymodel.cpp)
add_executable(stylequickapplytests ${STYLEQUICKAPPLYTESTS_SOURCES})
target_link_libraries(stylequickapplytests Qt6::Test Qt6::Core)
target_compile_definitions(stylequickapplytests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME stylequickapplytests COMMAND stylequickapplytests)
set_tests_properties(stylequickapplytests PROPERTIES LABELS "phase-3;quick-apply")

# Unit tests for the inherited object-style value model and named resources
set(OBJECTSTYLETESTS_SOURCES
	objectstyletests.cpp
	../styles/objectstyle.cpp
	../styles/style.cpp
	../styles/stylecontext.cpp
	../styles/stylecontextproxy.cpp
	../updatemanager.cpp
	../observable.h)
add_executable(objectstyletests ${OBJECTSTYLETESTS_SOURCES})
target_link_libraries(objectstyletests Qt6::Test Qt6::Core Qt6::Gui)
target_compile_definitions(objectstyletests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME objectstyletests COMMAND objectstyletests)
set_tests_properties(objectstyletests PROPERTIES LABELS "object-styles;phase-3")

# Unit tests for cross-platform missing-image filename discovery
set(IMAGELINKMATCHERTESTS_SOURCES imagelinkmatchertests.cpp ../imagelinkmatcher.cpp ../deferredtask.cpp)
add_executable(imagelinkmatchertests ${IMAGELINKMATCHERTESTS_SOURCES})
target_link_libraries(imagelinkmatchertests Qt6::Test Qt6::Core)
target_compile_definitions(imagelinkmatchertests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME imagelinkmatchertests COMMAND imagelinkmatchertests)
set_tests_properties(imagelinkmatchertests PROPERTIES LABELS "image-relinking;phase-4")

# Unit tests for byte-preserving embedded-image extraction and naming
set(EMBEDDEDIMAGEEXTRACTORTESTS_SOURCES embeddedimageextractortests.cpp ../embeddedimageextractor.cpp)
add_executable(embeddedimageextractortests ${EMBEDDEDIMAGEEXTRACTORTESTS_SOURCES})
target_link_libraries(embeddedimageextractortests Qt6::Test Qt6::Core)
target_compile_definitions(embeddedimageextractortests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME embeddedimageextractortests COMMAND embeddedimageextractortests)
set_tests_properties(embeddedimageextractortests PROPERTIES LABELS "embedded-image-extraction;phase-4")

set(IMAGECMYKEXPORTTESTS_SOURCES imagecmykexporttests.cpp ../imagecmykexport.cpp)
add_executable(imagecmykexporttests ${IMAGECMYKEXPORTTESTS_SOURCES})
target_link_libraries(imagecmykexporttests Qt6::Test Qt6::Core Qt6::Gui ${TIFF_LIBRARIES})
target_compile_definitions(imagecmykexporttests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME imagecmykexporttests COMMAND imagecmykexporttests)
set_tests_properties(imagecmykexporttests PROPERTIES LABELS "image-color-conversion;phase-4")

add_executable(imagealphacontourtests imagealphacontourtests.cpp ../imagealphasilhouette.cpp)
target_link_libraries(imagealphacontourtests ${TESTS_LIBRARIES} Qt6::Gui Qt6::Widgets)
target_compile_definitions(imagealphacontourtests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME imagealphacontourtests COMMAND imagealphacontourtests)

add_executable(collectmanifesttests collectmanifesttests.cpp ../collectmanifest.cpp)
target_link_libraries(collectmanifesttests Qt6::Test Qt6::Core)
target_compile_definitions(collectmanifesttests PRIVATE COMPILE_SCRIBUS_MAIN_APP)
add_test(NAME collectmanifesttests COMMAND collectmanifesttests)
set_tests_properties(collectmanifesttests PROPERTIES LABELS "collect-for-output;phase-4")
set_tests_properties(imagealphacontourtests PROPERTIES LABELS "image-contour;phase-4")
set_tests_properties(imagealphacontourtests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# End-to-end running-header tests use the installed application because the
# Scripter and file-format plugins are loaded from the installation layout.
if(APPLEBUNDLE)
	set(SCRIBUS_SCRIPT_TEST_EXECUTABLE
		"${APPLE_APP_DIR}/Apscribe.app/Contents/MacOS/Apscribe")
elseif(WIN32)
	set(SCRIBUS_SCRIPT_TEST_EXECUTABLE "${CMAKE_INSTALL_PREFIX}/Apscribe.exe")
else()
	set(SCRIBUS_SCRIPT_TEST_EXECUTABLE
		"${CMAKE_INSTALL_PREFIX}/bin/apscribe${TAG_VERSION}")
endif()

add_test(NAME runningheader_test_install
	COMMAND ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR} --config $<CONFIG>)
set_tests_properties(runningheader_test_install PROPERTIES
	FIXTURES_SETUP runningheader_test_app
	LABELS "integration;running-headers"
	TIMEOUT 180)

if(APSCRIBE_EPUB_REAL_FONT_DIR)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_real_workflow" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_real_workflow")
	add_test(NAME epub_real_font_workflow COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_real_workflow" --document-tests --suite=epub-real-fonts workflow)
	set_tests_properties(epub_real_font_workflow PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR};APSCRIBE_EPUB_SCRIPT_FONT_DIR=${APSCRIBE_EPUB_SCRIPT_FONT_DIR};APSCRIBE_EPUB_REAL_WORKFLOW_OUTPUT=${CMAKE_CURRENT_BINARY_DIR}/output-epub_real_workflow"
		FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fonts;ui;acceptance;persistence;phase-7"
		RUN_SERIAL TRUE TIMEOUT 90)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_font_identity")
	add_test(NAME epub_fixed_font_identity COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_font_identity" --document-tests --suite=epub-real-fonts fixedFontIdentity fixedFontIdentityGuards)
	set_tests_properties(epub_fixed_font_identity PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR}"
		FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;fonts;native-identity;persistence;phase-7"
		RUN_SERIAL TRUE TIMEOUT 180)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_font_features")
	add_test(NAME epub_fixed_font_features COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_font_features" --document-tests --suite=epub-real-fonts fixedFontFeatures fixedFontFeatureGuards)
	set_tests_properties(epub_fixed_font_features PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR}"
		FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;fonts;features;persistence;phase-7"
		RUN_SERIAL TRUE TIMEOUT 180)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_line_spacing")
	add_test(NAME epub_fixed_line_spacing COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_line_spacing" --document-tests --suite=epub-real-fonts fixedLineSpacing)
	set_tests_properties(epub_fixed_line_spacing PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR}"
		FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;fonts;typography;phase-7"
		RUN_SERIAL TRUE TIMEOUT 180)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_tabs")
	add_test(NAME epub_fixed_tabs COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_tabs" --document-tests --suite=epub-real-fonts fixedTabs fixedTabGuards)
	set_tests_properties(epub_fixed_tabs PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR}"
		FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;fonts;tabs;persistence;phase-7"
		RUN_SERIAL TRUE TIMEOUT 180)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_allcaps")
	add_test(NAME epub_fixed_allcaps COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_allcaps" --document-tests --suite=epub-real-fonts fixedAllCaps fixedAllCapGuards)
	set_tests_properties(epub_fixed_allcaps PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR}"
		FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;fonts;all-caps;persistence;phase-7"
		RUN_SERIAL TRUE TIMEOUT 180)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_smallcaps")
	add_test(NAME epub_fixed_smallcaps COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_smallcaps" --document-tests --suite=epub-real-fonts fixedSmallCaps fixedSmallCapGuards)
	set_tests_properties(epub_fixed_smallcaps PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR}"
		FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;fonts;small-caps;persistence;phase-7"
		RUN_SERIAL TRUE TIMEOUT 180)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_dropcaps")
	add_test(NAME epub_fixed_dropcaps COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_dropcaps" --document-tests --suite=epub-real-fonts fixedDropCaps fixedDropCapGuards)
	set_tests_properties(epub_fixed_dropcaps PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_REAL_FONT_DIR=${APSCRIBE_EPUB_REAL_FONT_DIR}"
		FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;fonts;drop-caps;persistence;phase-7"
		RUN_SERIAL TRUE TIMEOUT 180)
endif()

set(grep_style_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-grep_style_persistence")
set(grep_style_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-grep_style_persistence")
file(MAKE_DIRECTORY "${grep_style_prefs_dir}")
file(MAKE_DIRECTORY "${grep_style_output_dir}")
add_test(NAME grep_style_persistence
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${grep_style_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_grep_style_persistence.py")
set_tests_properties(grep_style_persistence PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${grep_style_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;grep-styles"
	PASS_REGULAR_EXPRESSION "GREP_STYLE_PERSISTENCE_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(epub_order_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_order")
set(epub_order_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_order")
file(MAKE_DIRECTORY "${epub_order_prefs_dir}" "${epub_order_output_dir}")
add_test(NAME epub_order_persistence
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${epub_order_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_order_persistence.py")
set_tests_properties(epub_order_persistence PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_order_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-reading-order;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_ORDER_PERSISTENCE_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(epub_nested_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_nested")
set(epub_nested_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_nested")
file(MAKE_DIRECTORY "${epub_nested_prefs_dir}" "${epub_nested_output_dir}")
add_test(NAME epub_nested_numbering
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_nested_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_nested_numbering.py")
set_tests_properties(epub_nested_numbering PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_nested_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;lists;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_NESTED_NUMBERING_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

set(epub_table_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_tables")
set(epub_table_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_tables")
file(MAKE_DIRECTORY "${epub_table_prefs_dir}" "${epub_table_output_dir}")
add_test(NAME epub_anchored_tables
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_table_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_anchored_tables.py")
set_tests_properties(epub_anchored_tables PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_table_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;tables;anchors;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_ANCHORED_TABLES_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_table_appearance" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_table_appearance")
add_test(NAME epub_table_appearance
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_table_appearance" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_table_appearance.py")
set_tests_properties(epub_table_appearance PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_table_appearance"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;tables;anchors;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_TABLE_APPEARANCE_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_table_borders" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_table_borders")
add_test(NAME epub_table_borders
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_table_borders" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_table_borders.py")
set_tests_properties(epub_table_borders PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_table_borders"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;tables;anchors;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_TABLE_BORDERS_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_interleaved_borders" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_interleaved_borders")
add_test(NAME epub_interleaved_borders
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_interleaved_borders" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_interleaved_borders.py")
set_tests_properties(epub_interleaved_borders PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_interleaved_borders"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;tables;anchors;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_INTERLEAVED_BORDERS_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_whole_side_borders" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_whole_side_borders")
add_test(NAME epub_whole_side_borders
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_whole_side_borders" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_whole_side_borders.py")
set_tests_properties(epub_whole_side_borders PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_whole_side_borders"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;tables;anchors;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_WHOLE_SIDE_BORDERS_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

set(epub_inline_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_inline")
set(epub_inline_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_inline")
file(MAKE_DIRECTORY "${epub_inline_prefs_dir}" "${epub_inline_output_dir}")
add_test(NAME epub_inline_images
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_inline_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_inline_images.py")
set_tests_properties(epub_inline_images PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_inline_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;images;anchors;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_INLINE_IMAGES_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_image_language" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_image_language")
add_test(NAME epub_image_language
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_image_language" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_image_language.py")
set_tests_properties(epub_image_language PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_image_language"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;images;accessibility;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_IMAGE_LANGUAGE_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_anchored_groups" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_anchored_groups")
add_test(NAME epub_anchored_groups
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_anchored_groups" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_anchored_groups.py")
set_tests_properties(epub_anchored_groups PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_anchored_groups"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;anchors;groups;styles;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_ANCHORED_GROUPS_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_anchored_rectangles" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_anchored_rectangles")
add_test(NAME epub_anchored_rectangles
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_anchored_rectangles" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_anchored_rectangles.py")
set_tests_properties(epub_anchored_rectangles PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_anchored_rectangles"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;anchors;vector;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_ANCHORED_RECTANGLES_PASSED"
	RUN_SERIAL TRUE TIMEOUT 60)

set(epub_content_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_content")
set(epub_content_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_content")
file(MAKE_DIRECTORY "${epub_content_prefs_dir}" "${epub_content_output_dir}")
add_test(NAME epub_content_text
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_content_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_content_text.py")
set_tests_properties(epub_content_text PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_content_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;text;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_CONTENT_TEXT_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

set(epub_links_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_links")
set(epub_links_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_links")
file(MAKE_DIRECTORY "${epub_links_prefs_dir}" "${epub_links_output_dir}")
add_test(NAME epub_links
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_links_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_links.py")
set_tests_properties(epub_links PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_links_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;links;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_LINKS_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

set(epub_references_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_references")
set(epub_references_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_references")
file(MAKE_DIRECTORY "${epub_references_prefs_dir}" "${epub_references_output_dir}")
add_test(NAME epub_references
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_references_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_references.py")
set_tests_properties(epub_references PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_references_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;references;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_REFERENCES_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

set(epub_notes_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_notes")
set(epub_notes_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_notes")
set(epub_native_notes_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_native_notes")
file(MAKE_DIRECTORY "${epub_notes_output_dir}" "${epub_notes_prefs_dir}" "${epub_native_notes_prefs_dir}")
add_test(NAME epub_native_notes
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_native_notes_prefs_dir}" --document-tests --suite=workspace epubNativeNotes)
set_tests_properties(epub_native_notes PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_NOTE_SOURCE=${epub_notes_output_dir}/native-notes.sla"
	FIXTURES_REQUIRED runningheader_test_app FIXTURES_SETUP epub_note_fixture
	LABELS "integration;epub-export;notes;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_grouped_native_notes")
add_test(NAME epub_grouped_native_notes
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_grouped_native_notes"
		--document-tests --suite=workspace epubGroupedNativeNotes)
set_tests_properties(epub_grouped_native_notes PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;notes;anchored-groups;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_list_anchored_blocks")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_native")
add_test(NAME epub_fixed_native
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_native"
		--document-tests --suite=workspace epubFixedNative epubFixedNativeGuards epubFixedNativePages)
set_tests_properties(epub_fixed_native PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 120)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_shapes")
add_test(NAME epub_fixed_shapes
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_shapes"
		--document-tests --suite=workspace epubFixedShapes epubFixedShapeGuards)
set_tests_properties(epub_fixed_shapes PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;artwork;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 180)
add_test(NAME epub_fixed_workflow
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_native"
		--document-tests --suite=workspace epubFixedWorkflow epubFixedSession epubFixedPresets)
set_tests_properties(epub_fixed_workflow PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;ui;phase-7" RUN_SERIAL TRUE TIMEOUT 120)
add_test(NAME epub_fixed_page_order
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_native"
		--document-tests --suite=workspace epubFixedPageOrder epubFixedPageOrderGuards epubFixedPageOrderDialog)
set_tests_properties(epub_fixed_page_order PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;reading-order;persistence;ui;phase-7" RUN_SERIAL TRUE TIMEOUT 150)
add_test(NAME epub_fixed_master_story_order
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_native"
		--document-tests --suite=workspace epubFixedMasterStoryOrder epubFixedMasterStoryOrderGuards epubFixedMasterStoryOrderDialog epubFixedPageIdentity epubFixedMasterOrderScopes epubFixedPageUndo)
set_tests_properties(epub_fixed_master_story_order PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;reading-order;masters;persistence;ui;phase-7" RUN_SERIAL TRUE TIMEOUT 180)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_images")
add_test(NAME epub_fixed_group_order
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_native"
		--document-tests --suite=workspace epubFixedGroupOrder epubFixedGroupOrderGuards epubFixedGroupOrderDialog)
set_tests_properties(epub_fixed_group_order PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;reading-order;groups;persistence;ui;phase-7" RUN_SERIAL TRUE TIMEOUT 180)
add_test(NAME epub_fixed_images
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_images"
		--document-tests --suite=workspace epubFixedImages epubFixedImageGuards)
set_tests_properties(epub_fixed_images PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;images;cropping;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 180)
add_test(NAME epub_fixed_cross_group_order
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_images"
		--document-tests --suite=workspace epubFixedCrossGroupOrder epubFixedCrossGroupGuards epubFixedCrossGroupDialog epubFixedCrossGroupLifecycle)
set_tests_properties(epub_fixed_cross_group_order PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;groups;reading-order;persistence;ui;phase-7" RUN_SERIAL TRUE TIMEOUT 180)
add_test(NAME epub_fixed_linked_contexts
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_images"
		--document-tests --suite=workspace epubFixedLinkedContexts epubFixedLinkedContextGuards epubFixedLinkedContextDialog)
set_tests_properties(epub_fixed_linked_contexts PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;anchors;tables;reading-order;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 240)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_list_marker_styles")
add_test(NAME epub_fixed_native_links
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_images"
		--document-tests --suite=workspace epubFixedNativeLinks epubFixedNativeLinkGuards epubFixedSourceAnchors)
set_tests_properties(epub_fixed_native_links PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;links;navigation;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 240)
add_test(NAME epub_fixed_empty_calls
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_images"
		--document-tests --suite=workspace epubFixedEmptyCalls)
set_tests_properties(epub_fixed_empty_calls PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;anchors;tables;reading-order;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 240)
add_test(NAME epub_fixed_cross_page_hosts
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_images"
		--document-tests --suite=workspace epubFixedCrossPageHosts epubFixedCrossPageHostGuards epubFixedCrossPageHostMigration epubFixedCrossPageHostDialog)
set_tests_properties(epub_fixed_cross_page_hosts PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;anchors;reading-order;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 240)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_masters")
add_test(NAME epub_fixed_masters
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_masters"
		--document-tests --suite=workspace epubFixedMasters epubFixedMasterGuards epubFixedMasterSource epubFixedMasterBudget)
set_tests_properties(epub_fixed_masters PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;masters;layers;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 180)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_anchors")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_master_context")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_linked_masters")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_master_wrap")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_tables")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_nested_tables")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_master_tables")
add_test(NAME epub_fixed_master_tables
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_master_tables"
		--document-tests --suite=workspace epubFixedMasterTables epubFixedMasterTableGuards)
set_tests_properties(epub_fixed_master_tables PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;tables;masters;paint;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 360)
add_test(NAME epub_fixed_nested_tables
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_nested_tables"
		--document-tests --suite=workspace epubFixedNestedTables epubFixedNestedTableGuards)
set_tests_properties(epub_fixed_nested_tables PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;tables;anchored-groups;paint;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 360)
add_test(NAME epub_fixed_tables
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_tables"
		--document-tests --suite=workspace epubFixedTables epubFixedTableGuards)
set_tests_properties(epub_fixed_tables PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;tables;paint;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 240)
add_test(NAME epub_fixed_master_wrap
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_master_wrap"
		--document-tests --suite=workspace epubFixedMasterWrap epubFixedMasterWrapGuards)
set_tests_properties(epub_fixed_master_wrap PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;masters;wrap;layers;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 240)
add_test(NAME epub_fixed_linked_masters
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_linked_masters"
		--document-tests --suite=workspace epubFixedLinkedMasters epubFixedLinkedMasterGuards)
set_tests_properties(epub_fixed_linked_masters PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;masters;chains;anchors;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 240)
add_test(NAME epub_fixed_master_context
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_master_context"
		--document-tests --suite=workspace epubFixedMasterContext epubFixedMasterContextGuards epubFixedMasterHeaderModes)
set_tests_properties(epub_fixed_master_context PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;masters;variables;anchors;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 240)
add_test(NAME epub_fixed_anchored_images
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_fixed_anchors"
		--document-tests --suite=workspace epubFixedAnchoredImages epubFixedAnchoredGuards)
set_tests_properties(epub_fixed_anchored_images PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;fixed-layout;images;anchored-groups;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 180)
add_test(NAME epub_list_marker_styles
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_list_marker_styles"
		--document-tests --suite=workspace epubListMarkerStyles epubListMarkerGuards)
set_tests_properties(epub_list_marker_styles PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;lists;fonts;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 120)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_tab_limits")
add_test(NAME epub_tab_limits
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_tab_limits"
		--document-tests --suite=workspace epubTabLimits)
set_tests_properties(epub_tab_limits PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;text;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 120)
add_test(NAME epub_list_anchored_blocks
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_list_anchored_blocks"
		--document-tests --suite=workspace epubListAnchoredBlocks)
set_tests_properties(epub_list_anchored_blocks PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;lists;anchored-objects;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_psd_sources")
add_test(NAME epub_psd_sources
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_psd_sources"
		--document-tests --suite=workspace epubPsdSources epubPsdGuards epubGrayPsdGuards epubIndexedPsdGuards epubGrayIccPsdGuards epubCmykPsdGuards)
set_tests_properties(epub_psd_sources PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;images;psd;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_psd_higher_depth")
add_test(NAME epub_psd_higher_depth
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_psd_higher_depth"
		--document-tests --suite=workspace epubHigherDepthSources)
set_tests_properties(epub_psd_higher_depth PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;images;psd;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_dropcap_styles")
add_test(NAME epub_dropcap_styles
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_dropcap_styles"
		--document-tests --suite=workspace epubDropCapStyles epubDropCapStyleGuards)
set_tests_properties(epub_dropcap_styles PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;typography;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_paragraph_font_base")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_hatch_artwork")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_pattern_masks")
add_test(NAME epub_pattern_masks
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_pattern_masks"
		--document-tests --suite=workspace epubPatternImageMasks epubOriginalPatternMasks epubOriginalPatternGuards epubArtworkWorkingRgb)
set_tests_properties(epub_pattern_masks PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;images;pattern-mask;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
add_test(NAME epub_hatch_artwork
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_hatch_artwork"
		--document-tests --suite=workspace epubHatchArtwork)
set_tests_properties(epub_hatch_artwork PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;artwork;hatch;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_heading_images")
add_test(NAME epub_heading_images
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_heading_images"
		--document-tests --suite=workspace epubHeadingImages)
set_tests_properties(epub_heading_images PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;headings;anchored-objects;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
add_test(NAME epub_paragraph_font_base
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_paragraph_font_base"
		--document-tests --suite=workspace epubParagraphFontBase)
set_tests_properties(epub_paragraph_font_base PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;typography;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-image_multitone_kernels")
add_test(NAME image_multitone_kernels
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-image_multitone_kernels"
		--document-tests --suite=workspace epubMultitoneKernels)
set_tests_properties(image_multitone_kernels PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;images;rendering;epub-export;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
add_test(NAME epub_notes
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_notes_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_notes.py")
set_tests_properties(epub_notes PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_NOTE_SOURCE=${epub_notes_output_dir}/native-notes.sla;SCRIBUS_TEST_OUTPUT_DIR=${epub_notes_output_dir}"
	FIXTURES_REQUIRED "runningheader_test_app;epub_note_fixture"
	LABELS "integration;epub-export;notes;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_NOTES_PASSED"
	RUN_SERIAL TRUE TIMEOUT 60)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_paragraph_shading" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_paragraph_shading")
add_test(NAME epub_paragraph_shading
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_paragraph_shading" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_paragraph_shading.py")
set_tests_properties(epub_paragraph_shading PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_NOTE_SOURCE=${epub_notes_output_dir}/native-notes.sla;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_paragraph_shading"
	FIXTURES_REQUIRED "runningheader_test_app;epub_note_fixture"
	LABELS "integration;epub-export;appearance;lists;notes;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_PARAGRAPH_SHADING_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_drop_caps" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_drop_caps")
add_test(NAME epub_drop_caps
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_drop_caps" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_drop_caps.py")
set_tests_properties(epub_drop_caps PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_NOTE_SOURCE=${epub_notes_output_dir}/native-notes.sla;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_drop_caps"
	FIXTURES_REQUIRED "runningheader_test_app;epub_note_fixture"
	LABELS "integration;epub-export;appearance;typography;notes;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_DROP_CAPS_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_text_containers" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_text_containers")
add_test(NAME epub_text_containers COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_text_containers" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_text_containers.py")
set_tests_properties(epub_text_containers PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_text_containers"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;appearance;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_TEXT_CONTAINERS_PASSED" RUN_SERIAL TRUE TIMEOUT 90)

set(epub_variables_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_variables")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_image_effects" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_image_effects")
add_test(NAME epub_image_effects COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_image_effects" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_image_effects.py")
set_tests_properties(epub_image_effects PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_image_effects"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;epub-image;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_IMAGE_EFFECTS_PASSED" RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_jpeg_orientation" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_jpeg_orientation")
add_test(NAME epub_jpeg_orientation COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_jpeg_orientation" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_jpeg_orientation.py")
set_tests_properties(epub_jpeg_orientation PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_jpeg_orientation"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;epub-image;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_JPEG_ORIENTATION_PASSED" RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_table_lists" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_table_lists")
add_test(NAME epub_table_lists COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_table_lists" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_table_lists.py")
set_tests_properties(epub_table_lists PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_table_lists"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;tables;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_TABLE_LISTS_PASSED" RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_dropcap_blocks" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_dropcap_blocks")
add_test(NAME epub_dropcap_blocks COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_dropcap_blocks" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_dropcap_blocks.py")
set_tests_properties(epub_dropcap_blocks PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_dropcap_blocks"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;drop-caps;anchors;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_DROP_CAP_BLOCKS_PASSED" RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_leading" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_leading")
add_test(NAME epub_leading COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_leading" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_leading.py")
set_tests_properties(epub_leading PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_leading"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;typography;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_LEADING_PASSED" RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_cross_scope" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_cross_scope")
add_test(NAME epub_cross_scope COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_cross_scope" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_cross_scope.py")
set_tests_properties(epub_cross_scope PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_cross_scope"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;references;anchors;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_CROSS_SCOPE_PASSED" RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_mixed_anchors" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_mixed_anchors")
add_test(NAME epub_mixed_anchors COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_mixed_anchors" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_mixed_anchors.py")
set_tests_properties(epub_mixed_anchors PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_mixed_anchors"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;anchored-objects;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_MIXED_ANCHORS_PASSED" RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_artwork" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_artwork")
add_test(NAME epub_artwork COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
	--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_artwork" --no-gui
	--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_artwork.py")
set_tests_properties(epub_artwork PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_artwork"
	FIXTURES_REQUIRED runningheader_test_app LABELS "integration;epub-export;artwork;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_ARTWORK_PASSED" RUN_SERIAL TRUE TIMEOUT 90)
set(epub_variables_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_variables")
set(epub_native_variables_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_native_variables")
set(epub_publication_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_publication_dialog")
file(MAKE_DIRECTORY "${epub_variables_output_dir}" "${epub_variables_prefs_dir}" "${epub_native_variables_prefs_dir}" "${epub_publication_prefs_dir}")
add_test(NAME epub_publication_dialog
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_publication_prefs_dir}" --document-tests --suite=workspace epubPublicationDialog)
set_tests_properties(epub_publication_dialog PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;metadata;ui;phase-7"
	RUN_SERIAL TRUE TIMEOUT 30)
add_test(NAME epub_native_variables
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_native_variables_prefs_dir}" --document-tests --suite=workspace epubVariableText)
set_tests_properties(epub_native_variables PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_VARIABLE_SOURCE=${epub_variables_output_dir}/native-variables.sla"
	FIXTURES_REQUIRED runningheader_test_app FIXTURES_SETUP epub_variable_fixture
	LABELS "integration;epub-export;variables;notes;tables;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_workflow_dialog")
add_test(NAME epub_workflow_dialog
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_workflow_dialog" --document-tests --suite=workspace epubWorkflowDialog)
set_tests_properties(epub_workflow_dialog PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;ui;reading-order;phase-7"
	RUN_SERIAL TRUE TIMEOUT 30)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_session_setup"
	"${CMAKE_CURRENT_BINARY_DIR}/output-epub_session_setup")
add_test(NAME epub_session_setup
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_session_setup"
		--document-tests --suite=workspace epubSessionSetup)
set_tests_properties(epub_session_setup PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_SETUP_SCREENSHOT=${CMAKE_CURRENT_BINARY_DIR}/output-epub_session_setup/general.png"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;ui;session;metadata;styles;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_export_presets"
	"${CMAKE_CURRENT_BINARY_DIR}/output-epub_export_presets")
add_test(NAME epub_export_presets
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_export_presets"
		--document-tests --suite=workspace epubExportPresets)
set_tests_properties(epub_export_presets PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_PRESETS_SCREENSHOT=${CMAKE_CURRENT_BINARY_DIR}/output-epub_export_presets/presets.png"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;ui;presets;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_font_api"
	"${CMAKE_CURRENT_BINARY_DIR}/output-epub_font_api")
add_test(NAME epub_font_api
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_font_api" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_fonts.py")
set_tests_properties(epub_font_api PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_font_api"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;fonts;scripter;phase-7"
	RUN_SERIAL TRUE TIMEOUT 120)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_font_dialog"
	"${CMAKE_CURRENT_BINARY_DIR}/output-epub_font_dialog")
add_test(NAME epub_font_dialog
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_font_dialog"
		--document-tests --suite=workspace epubFontDialog)
set_tests_properties(epub_font_dialog PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_FONT_PROOFS=${CMAKE_CURRENT_BINARY_DIR}/output-epub_font_dialog"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;ui;fonts;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_responsive_dialog"
	"${CMAKE_CURRENT_BINARY_DIR}/output-epub_responsive_dialog")
add_test(NAME epub_responsive_dialog
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_responsive_dialog"
		--document-tests --suite=workspace epubResponsiveDialog)
set_tests_properties(epub_responsive_dialog PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_RESPONSIVE_PROOFS=${CMAKE_CURRENT_BINARY_DIR}/output-epub_responsive_dialog"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;ui;accessibility;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_source_navigation"
	"${CMAKE_CURRENT_BINARY_DIR}/output-epub_source_navigation")
add_test(NAME epub_source_navigation
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_source_navigation"
		--document-tests --suite=workspace epubSourceNavigation)
set_tests_properties(epub_source_navigation PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_SOURCE_SCREENSHOT=${CMAKE_CURRENT_BINARY_DIR}/output-epub_source_navigation/preflight.png"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;preflight;navigation;ui;session;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
add_test(NAME epub_variables
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_variables_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_variables.py")
set_tests_properties(epub_variables PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_VARIABLE_SOURCE=${epub_variables_output_dir}/native-variables.sla;SCRIBUS_TEST_OUTPUT_DIR=${epub_variables_output_dir}"
	FIXTURES_REQUIRED "runningheader_test_app;epub_variable_fixture"
	LABELS "integration;epub-export;variables;notes;tables;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_VARIABLES_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

set(epub_bullets_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_bullets")
set(epub_bullets_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_bullets")
set(epub_native_bullets_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_native_bullets")
file(MAKE_DIRECTORY "${epub_bullets_output_dir}" "${epub_bullets_prefs_dir}" "${epub_native_bullets_prefs_dir}")
add_test(NAME epub_native_bullets
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_native_bullets_prefs_dir}" --document-tests --suite=workspace epubCustomBullets)
set_tests_properties(epub_native_bullets PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_BULLET_SOURCE=${epub_bullets_output_dir}/native-bullets.sla"
	FIXTURES_REQUIRED runningheader_test_app FIXTURES_SETUP epub_bullet_fixture
	LABELS "integration;epub-export;lists;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
add_test(NAME epub_bullets
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${epub_bullets_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_bullets.py")
set_tests_properties(epub_bullets PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_BULLET_SOURCE=${epub_bullets_output_dir}/native-bullets.sla;SCRIBUS_TEST_OUTPUT_DIR=${epub_bullets_output_dir}"
	FIXTURES_REQUIRED "runningheader_test_app;epub_bullet_fixture"
	LABELS "integration;epub-export;lists;persistence;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_BULLETS_PASSED"
	RUN_SERIAL TRUE TIMEOUT 60)

set(epub_style_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_style_mappings")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_cover_dialog" "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_cover" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_cover")
add_test(NAME epub_cover_dialog
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_cover_dialog"
		--document-tests --suite=workspace epubCoverWorkflow)
set_tests_properties(epub_cover_dialog PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_COVER_DIALOG_SCREENSHOT=${CMAKE_CURRENT_BINARY_DIR}/output-epub_cover/cover-dialog.png"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;cover;ui;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
add_test(NAME epub_cover
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_cover" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_cover.py")
set_tests_properties(epub_cover PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_cover"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;cover;scripter;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_COVER_PASSED"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_chapter_dialog" "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_chapter_plan" "${CMAKE_CURRENT_BINARY_DIR}/output-epub_chapter_plan")
add_test(NAME epub_chapter_dialog
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_chapter_dialog"
		--document-tests --suite=workspace epubChapterPlanning)
set_tests_properties(epub_chapter_dialog PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;chapters;ui;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
add_test(NAME epub_chapter_plan
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_chapter_plan" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_chapter_plan.py")
set_tests_properties(epub_chapter_plan PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/output-epub_chapter_plan"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;chapters;scripter;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_CHAPTER_PLAN_PASSED"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_neutral_mapping"
	"${CMAKE_CURRENT_BINARY_DIR}/output-epub_neutral_mapping")
add_test(NAME epub_neutral_character_mapping
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_neutral_mapping"
		--document-tests --suite=workspace epubNeutralCharacterMapping)
set_tests_properties(epub_neutral_character_mapping PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_NEUTRAL_SCREENSHOT=${CMAKE_CURRENT_BINARY_DIR}/output-epub_neutral_mapping/styles.png"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;styles;appearance;persistence;undo-redo;ui;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${epub_style_output_dir}" "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_native_style_mappings" "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_style_mappings")
add_test(NAME epub_native_style_mappings
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_native_style_mappings"
		--document-tests --suite=workspace epubStyleMappings)
set_tests_properties(epub_native_style_mappings PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_STYLE_SOURCE=${epub_style_output_dir}/native-style-mappings.sla"
	FIXTURES_REQUIRED runningheader_test_app FIXTURES_SETUP epub_style_fixture
	LABELS "integration;epub-export;styles;persistence;undo-redo;ui;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
add_test(NAME epub_style_mappings
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_style_mappings" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_style_mappings.py")
set_tests_properties(epub_style_mappings PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_EPUB_STYLE_SOURCE=${epub_style_output_dir}/native-style-mappings.sla;SCRIBUS_TEST_OUTPUT_DIR=${epub_style_output_dir}"
	FIXTURES_REQUIRED "runningheader_test_app;epub_style_fixture"
	LABELS "integration;epub-export;styles;persistence;scripter;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_STYLE_MAPPINGS_PASSED"
	RUN_SERIAL TRUE TIMEOUT 60)

set(epub_image_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_image")
set(epub_image_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_image")
file(MAKE_DIRECTORY "${epub_image_prefs_dir}" "${epub_image_output_dir}")
add_test(NAME epub_image_frame_preflight
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${epub_image_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_image_frame_preflight.py")
set_tests_properties(epub_image_frame_preflight PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_image_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-image;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_IMAGE_FRAME_PREFLIGHT_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(epub_mixed_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_mixed")
set(epub_mixed_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-epub_mixed")
file(MAKE_DIRECTORY "${epub_mixed_prefs_dir}" "${epub_mixed_output_dir}")
add_test(NAME epub_mixed_reading_order
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${epub_mixed_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_epub_mixed_reading_order.py")
set_tests_properties(epub_mixed_reading_order PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${epub_mixed_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-reading-order;epub-image;phase-7"
	PASS_REGULAR_EXPRESSION "EPUB_MIXED_READING_ORDER_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(dynamic_variable_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-dynamic_variables")
set(dynamic_variable_output "${CMAKE_CURRENT_BINARY_DIR}/dynamic_variables.sla")
file(MAKE_DIRECTORY "${dynamic_variable_prefs_dir}")
add_test(NAME dynamic_variables
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${dynamic_variable_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_dynamic_variables.py")
set_tests_properties(dynamic_variables PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_DYNAMIC_VARIABLE_TEST_OUTPUT=${dynamic_variable_output}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;dynamic-variables;phase-1"
	PASS_REGULAR_EXPRESSION "DYNAMIC_VARIABLE_TEST_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(settext_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-settext_styles")
set(settext_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-settext_styles")
file(MAKE_DIRECTORY "${settext_prefs_dir}" "${settext_output_dir}")
add_test(NAME settext_preserves_styles
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${settext_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_settext_preserves_styles.py")
set_tests_properties(settext_preserves_styles PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${settext_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;scripter;text-formatting"
	PASS_REGULAR_EXPRESSION "SETTEXT_STYLES_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(html_list_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-html_list")
set(html_list_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-html_list")
file(MAKE_DIRECTORY "${html_list_prefs_dir}" "${html_list_output_dir}")
add_test(NAME html_ordered_list_start
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${html_list_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_html_ordered_list_start.py")
set_tests_properties(html_ordered_list_start PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${html_list_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;scripter;html-import"
	PASS_REGULAR_EXPRESSION "HTML_ORDERED_LIST_START_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(list_marker_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-list_markers")
set(list_marker_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-list_markers")
file(MAKE_DIRECTORY "${list_marker_prefs_dir}" "${list_marker_output_dir}")
add_test(NAME list_marker_formatting
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${list_marker_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_list_marker_formatting.py")
set_tests_properties(list_marker_formatting PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${list_marker_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;persistence;lists;text-formatting"
	PASS_REGULAR_EXPRESSION "LIST_MARKER_FORMATTING_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(hyphenation_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-hyphenation_ignore")
set(hyphenation_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-hyphenation_ignore")
file(MAKE_DIRECTORY "${hyphenation_prefs_dir}" "${hyphenation_output_dir}")
add_test(NAME hyphenation_ignore_list
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${hyphenation_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_hyphenation_ignore_list.py")
set_tests_properties(hyphenation_ignore_list PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${hyphenation_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;persistence;hyphenation"
	PASS_REGULAR_EXPRESSION "HYPHENATION_IGNORE_LIST_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(table_paragraph_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-table_paragraph_style")
set(text_mark_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-text_mark_api")
file(MAKE_DIRECTORY "${text_mark_prefs_dir}")
add_test(NAME text_mark_api
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${text_mark_prefs_dir}" --no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_text_mark_api.py")
set_tests_properties(text_mark_api PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;scripter;text;marks;undo-redo;persistence"
	PASS_REGULAR_EXPRESSION "TEXT_MARK_API_PASSED"
	RUN_SERIAL TRUE TIMEOUT 90)

set(workspace_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_verification")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-body_paragraph_default")
add_test(NAME body_paragraph_default
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-body_paragraph_default"
		--document-tests --suite=workspace bodyParagraphDefault)
set_tests_properties(body_paragraph_default PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;styles;epub-export;persistence;ui;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_publication_inclusion")
add_test(NAME epub_publication_inclusion
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_publication_inclusion"
		--document-tests --suite=workspace epubPublicationInclusion)
set_tests_properties(epub_publication_inclusion PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;publication;undo-redo;persistence;ui;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_order_undo")
add_test(NAME epub_order_undo
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-epub_order_undo"
		--document-tests --suite=workspace epubReadingOrderUndo)
set_tests_properties(epub_order_undo PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;reading-order;undo-redo;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-preflight_navigation")
add_test(NAME preflight_navigation
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-preflight_navigation"
		--document-tests --suite=workspace preflightNavigation)
set_tests_properties(preflight_navigation PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;preflight;navigation;ui;lifecycle"
	RUN_SERIAL TRUE TIMEOUT 60)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-live_preflight" "${CMAKE_CURRENT_BINARY_DIR}/output-live_preflight")
add_test(NAME live_preflight
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-live_preflight"
		--document-tests --suite=workspace liveDocumentPreflight liveEpubPreflight)
set_tests_properties(live_preflight PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_LIVE_PREFLIGHT_SCREENSHOT=${CMAKE_CURRENT_BINARY_DIR}/output-live_preflight/epub-content.png"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;preflight;epub-export;ui;lifecycle"
	RUN_SERIAL TRUE TIMEOUT 60)
set(script_shaping_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-script_shaping")
set(script_shaping_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-script_shaping")
file(MAKE_DIRECTORY "${script_shaping_prefs_dir}" "${script_shaping_output_dir}")
add_test(NAME script_shaping
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${script_shaping_prefs_dir}" --document-tests --suite=script-shaping)
set_tests_properties(script_shaping PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;APSCRIBE_SCRIPT_QA_OUTPUT=${script_shaping_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;typography;indic;rtl;persistence"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${workspace_prefs_dir}")
add_test(NAME workspace_verification
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${workspace_prefs_dir}" --document-tests --suite=workspace --workspace-part=core-a)
set_tests_properties(workspace_verification PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;anchored-objects;inspector;ui;undo-redo;persistence"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_core_b")
add_test(NAME workspace_verification_core_b
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_core_b"
		--document-tests --suite=workspace --workspace-part=core-b)
set_tests_properties(workspace_verification_core_b PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;anchored-objects;inspector;ui;undo-redo;persistence"
	RUN_SERIAL TRUE TIMEOUT 90)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_epub_verification")
add_test(NAME workspace_verification_epub
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_epub_verification"
		--document-tests --suite=workspace --workspace-part=epub-a)
set_tests_properties(workspace_verification_epub PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;ui;undo-redo;persistence;phase-7"
	# Automatic disjoint EPUB shards retain every function/data/lifecycle slot.
	RUN_SERIAL TRUE TIMEOUT 180)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_epub_verification_b")
add_test(NAME workspace_verification_epub_b
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_epub_verification_b"
		--document-tests --suite=workspace --workspace-part=epub-b)
set_tests_properties(workspace_verification_epub_b PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;ui;undo-redo;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 180)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_epub_verification_c")
add_test(NAME workspace_verification_epub_c
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
		--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_epub_verification_c"
		--document-tests --suite=workspace --workspace-part=epub-c)
set_tests_properties(workspace_verification_epub_c PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;epub-export;ui;undo-redo;persistence;phase-7"
	RUN_SERIAL TRUE TIMEOUT 180)
foreach(epub_shard d e f g)
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_epub_verification_${epub_shard}")
	add_test(NAME workspace_verification_epub_${epub_shard}
		COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}" --no-splash
			--prefs "${CMAKE_CURRENT_BINARY_DIR}/prefs-workspace_epub_verification_${epub_shard}"
			--document-tests --suite=workspace --workspace-part=epub-${epub_shard})
	set_tests_properties(workspace_verification_epub_${epub_shard} PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen" FIXTURES_REQUIRED runningheader_test_app
		LABELS "integration;epub-export;ui;undo-redo;persistence;phase-7" RUN_SERIAL TRUE TIMEOUT 180)
endforeach()
file(MAKE_DIRECTORY "${table_paragraph_prefs_dir}")
add_test(NAME table_paragraph_style_selection
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${table_paragraph_prefs_dir}" --document-tests)
set_tests_properties(table_paragraph_style_selection PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;tables;styles;undo-redo;persistence;ui"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(document_zoom_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-document_zoom")
file(MAKE_DIRECTORY "${document_zoom_prefs_dir}")
add_test(NAME document_zoom_position
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${document_zoom_prefs_dir}" --document-tests --suite=zoom)
set_tests_properties(document_zoom_position PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;ui;zoom;input"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(style_cleanup_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-style_cleanup")
file(MAKE_DIRECTORY "${style_cleanup_prefs_dir}")
add_test(NAME style_cleanup_dependencies
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${style_cleanup_prefs_dir}" --document-tests --suite=style-cleanup)
set_tests_properties(style_cleanup_dependencies PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;styles;persistence;grep-styles"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(style_settings_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-style_settings")
file(MAKE_DIRECTORY "${style_settings_prefs_dir}")
add_test(NAME style_settings_references
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${style_settings_prefs_dir}" --document-tests --suite=style-settings)
set_tests_properties(style_settings_references PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;styles;persistence;ui"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(toc_alignment_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-toc_alignment")
file(MAKE_DIRECTORY "${toc_alignment_prefs_dir}")
add_test(NAME toc_default_alignment
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${toc_alignment_prefs_dir}" --document-tests --suite=toc-alignment)
set_tests_properties(toc_default_alignment PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;toc;styles;persistence;ui"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(sla_validation_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-sla_validation")
file(MAKE_DIRECTORY "${sla_validation_prefs_dir}")
add_test(NAME sla_load_validation
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash --prefs "${sla_validation_prefs_dir}" --document-tests --suite=sla-validation)
set_tests_properties(sla_load_validation PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;file-loading;persistence;recovery"
	RUN_SERIAL TRUE
	# Includes 120 fill/stroke/mask mirror round trips across three loaders and
	# compressed/uncompressed files; keep slower native platforms bounded too.
	TIMEOUT 180)

set(data_merge_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-data_merge")
set(data_merge_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-data_merge")
file(MAKE_DIRECTORY "${data_merge_prefs_dir}" "${data_merge_output_dir}")
add_test(NAME data_merge_record
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${data_merge_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_data_merge.py")
set_tests_properties(data_merge_record PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${data_merge_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;data-merge;phase-5"
	PASS_REGULAR_EXPRESSION "DATA_MERGE_TEST_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

add_test(NAME data_publish_job
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${data_merge_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_data_publish.py")
set_tests_properties(data_publish_job PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${data_merge_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;data-merge;catalogue;phase-5"
	PASS_REGULAR_EXPRESSION "DATA_PUBLISH_TEST_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

add_test(NAME headless_script_failure
	COMMAND ${CMAKE_COMMAND}
		"-DAPP=${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		"-DPREFS=${data_merge_prefs_dir}"
		"-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_headless_script_failure.py"
		-P "${CMAKE_CURRENT_SOURCE_DIR}/check_headless_failure.cmake")
set_tests_properties(headless_script_failure PROPERTIES
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;data-merge;phase-5"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(idml_rejection_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-idml_rejection")
set(idml_rejection_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-idml_rejection")
file(MAKE_DIRECTORY "${idml_rejection_prefs_dir}" "${idml_rejection_output_dir}")
add_test(NAME idml_rejection
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${idml_rejection_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_idml_rejection.py")
set_tests_properties(idml_rejection PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${idml_rejection_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;idml-import;phase-6"
	PASS_REGULAR_EXPRESSION "IDML_REJECTION_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 60)

set(idml_minimal_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-idml_minimal")
set(idml_minimal_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-idml_minimal")
file(MAKE_DIRECTORY "${idml_minimal_prefs_dir}" "${idml_minimal_output_dir}")
add_test(NAME idml_minimal_import
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${idml_minimal_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_idml_minimal_import.py")
set_tests_properties(idml_minimal_import PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${idml_minimal_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;idml-import;phase-6"
	PASS_REGULAR_EXPRESSION "IDML_MINIMAL_IMPORT_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 60)

set(idml_master_names_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-idml_master_names")
set(idml_master_names_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-idml_master_names")
file(MAKE_DIRECTORY "${idml_master_names_prefs_dir}" "${idml_master_names_output_dir}")
add_test(NAME idml_master_names
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${idml_master_names_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_idml_master_names.py")
set_tests_properties(idml_master_names PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${idml_master_names_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;idml-import;masters;persistence;phase-6"
	PASS_REGULAR_EXPRESSION "IDML_MASTER_NAMES_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 60)

set(idml_text_styles_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-idml_text_styles")
set(idml_text_styles_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-idml_text_styles")
file(MAKE_DIRECTORY "${idml_text_styles_prefs_dir}" "${idml_text_styles_output_dir}")
add_test(NAME idml_text_styles
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${idml_text_styles_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_idml_text_styles.py")
set_tests_properties(idml_text_styles PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${idml_text_styles_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;idml-import;styles;persistence;phase-6"
	PASS_REGULAR_EXPRESSION "IDML_TEXT_STYLES_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 60)

set(pagemaker_import_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-pagemaker_import")
set(pagemaker_import_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-pagemaker_import")
file(MAKE_DIRECTORY "${pagemaker_import_prefs_dir}" "${pagemaker_import_output_dir}")
add_test(NAME pagemaker_import
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${pagemaker_import_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_pagemaker_import.py")
set_tests_properties(pagemaker_import PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${pagemaker_import_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;pagemaker-import;phase-6"
	PASS_REGULAR_EXPRESSION "PAGEMAKER_IMPORT_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 300)

set(object_style_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-object_style_persistence")
set(object_style_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-object_style_persistence")
file(MAKE_DIRECTORY "${object_style_prefs_dir}")
file(MAKE_DIRECTORY "${object_style_output_dir}")
add_test(NAME object_style_persistence
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${object_style_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_object_style_persistence.py")
set_tests_properties(object_style_persistence PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${object_style_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;object-styles;phase-3"
	PASS_REGULAR_EXPRESSION "OBJECT_STYLE_PERSISTENCE_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(object_style_scripter_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-object_style_scripter")
set(object_style_scripter_output "${CMAKE_CURRENT_BINARY_DIR}/object_style_scripter.sla")
file(MAKE_DIRECTORY "${object_style_scripter_prefs_dir}")
add_test(NAME object_style_scripter
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${object_style_scripter_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_object_style_scripter.py")
set_tests_properties(object_style_scripter PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_OBJECT_STYLE_SCRIPT_OUTPUT=${object_style_scripter_output}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;object-styles;phase-3;scripter"
	PASS_REGULAR_EXPRESSION "OBJECT_STYLE_SCRIPTER_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(object_style_import_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-object_style_import")
set(object_style_import_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-object_style_import")
file(MAKE_DIRECTORY "${object_style_import_prefs_dir}")
file(MAKE_DIRECTORY "${object_style_import_output_dir}")
add_test(NAME object_style_import_scripter
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${object_style_import_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_object_style_import.py")
set_tests_properties(object_style_import_scripter PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${object_style_import_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;object-styles;phase-3;scripter"
	PASS_REGULAR_EXPRESSION "OBJECT_STYLE_IMPORT_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

set(object_style_management_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-object_style_management")
set(object_style_management_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-object_style_management")
file(MAKE_DIRECTORY "${object_style_management_prefs_dir}")
file(MAKE_DIRECTORY "${object_style_management_output_dir}")
add_test(NAME object_style_management_scripter
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${object_style_management_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_object_style_management.py")
set_tests_properties(object_style_management_scripter PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${object_style_management_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;object-styles;phase-3;scripter;undo-redo"
	PASS_REGULAR_EXPRESSION "OBJECT_STYLE_MANAGEMENT_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 180)

function(add_running_header_test test_name script_name pass_marker timeout_seconds)
	set(test_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-${test_name}")
	set(test_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-${test_name}")
	file(MAKE_DIRECTORY "${test_prefs_dir}")
	file(MAKE_DIRECTORY "${test_output_dir}")
	add_test(NAME ${test_name}
		COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
			--no-splash
			--prefs "${test_prefs_dir}"
			--no-gui
			--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/${script_name}")
	set_tests_properties(${test_name} PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${test_output_dir}"
		FIXTURES_REQUIRED runningheader_test_app
		LABELS "integration;running-headers;phase-2"
		PASS_REGULAR_EXPRESSION "${pass_marker}"
		RUN_SERIAL TRUE
		TIMEOUT ${timeout_seconds})
endfunction()

add_running_header_test(runningheader_masters test_running_header_masters.py
	"RUNNING_HEADER_MASTERS_QA_PASSED" 180)
add_running_header_test(runningheader_spreads test_running_header_spreads.py
	"RUNNING_HEADER_SPREADS_QA_PASSED" 120)
add_running_header_test(runningheader_sections test_running_header_sections.py
	"RUNNING_HEADER_SECTIONS_QA_PASSED" 120)
add_running_header_test(runningheader_scale test_running_header_scale.py
	"RUNNING_HEADER_SCALE_QA_PASSED" 180)

set(crossreference_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-crossreference_core")
set(crossreference_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-crossreference_core")
file(MAKE_DIRECTORY "${crossreference_prefs_dir}")
file(MAKE_DIRECTORY "${crossreference_output_dir}")
add_test(NAME crossreference_core
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${crossreference_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_cross_references.py")
set_tests_properties(crossreference_core PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${crossreference_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;cross-references;phase-3"
	PASS_REGULAR_EXPRESSION "CROSS_REFERENCE_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

set(anchored_object_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-anchored_objects")
set(anchored_object_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-anchored_objects")
file(MAKE_DIRECTORY "${anchored_object_prefs_dir}")
file(MAKE_DIRECTORY "${anchored_object_output_dir}")
add_test(NAME anchored_objects
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${anchored_object_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_anchored_objects.py")
set_tests_properties(anchored_objects PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${anchored_object_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;anchored-objects;phase-3"
	PASS_REGULAR_EXPRESSION "ANCHORED_OBJECT_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

set(image_relink_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-image-relink")
set(image_relink_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-image-relink")
file(MAKE_DIRECTORY "${image_relink_prefs_dir}")
file(MAKE_DIRECTORY "${image_relink_output_dir}")
add_test(NAME image_relinking
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${image_relink_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_image_relinking.py")
set_tests_properties(image_relinking PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${image_relink_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;image-relinking;phase-4;scripter;undo-redo"
	PASS_REGULAR_EXPRESSION "IMAGE_RELINK_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

set(image_link_replacement_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-image-link-replacement")
set(image_link_replacement_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-image-link-replacement")
file(MAKE_DIRECTORY "${image_link_replacement_prefs_dir}")
file(MAKE_DIRECTORY "${image_link_replacement_output_dir}")
add_test(NAME image_link_replacement
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${image_link_replacement_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_image_link_replacement.py")
set_tests_properties(image_link_replacement PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${image_link_replacement_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;image-relinking;phase-4;scripter;undo-redo;persistence"
	PASS_REGULAR_EXPRESSION "IMAGE_LINK_REPLACEMENT_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

set(embedded_image_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-embedded-image")
set(embedded_image_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-embedded-image")
file(MAKE_DIRECTORY "${embedded_image_prefs_dir}")
file(MAKE_DIRECTORY "${embedded_image_output_dir}")
add_test(NAME embedded_image_extraction
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${embedded_image_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_embedded_image_extraction.py")
set_tests_properties(embedded_image_extraction PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${embedded_image_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;embedded-images;phase-4;scripter;undo-redo;persistence"
	PASS_REGULAR_EXPRESSION "EMBEDDED_IMAGE_EXTRACTION_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

set(document_font_replacement_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-document-font-replacement")
set(document_font_replacement_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-document-font-replacement")
file(MAKE_DIRECTORY "${document_font_replacement_prefs_dir}")
file(MAKE_DIRECTORY "${document_font_replacement_output_dir}")
add_test(NAME document_font_replacement
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${document_font_replacement_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_document_font_replacement.py")
set_tests_properties(document_font_replacement PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${document_font_replacement_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;font-replacement;phase-4;scripter;undo-redo;persistence"
	PASS_REGULAR_EXPRESSION "DOCUMENT_FONT_REPLACEMENT_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

set(rgb_to_cmyk_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-rgb-to-cmyk")
set(rgb_to_cmyk_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-rgb-to-cmyk")
file(MAKE_DIRECTORY "${rgb_to_cmyk_prefs_dir}")
file(MAKE_DIRECTORY "${rgb_to_cmyk_output_dir}")
add_test(NAME rgb_to_cmyk
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${rgb_to_cmyk_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_rgb_to_cmyk.py")
set_tests_properties(rgb_to_cmyk PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${rgb_to_cmyk_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;rgb-to-cmyk;phase-4;scripter;undo-redo;persistence"
	PASS_REGULAR_EXPRESSION "RGB_TO_CMYK_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

set(image_cmyk_export_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-image-cmyk-export")
set(image_alpha_contour_prefs_dir "${CMAKE_CURRENT_BINARY_DIR}/prefs-image-alpha-contour")
set(image_alpha_contour_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-image-alpha-contour")
file(MAKE_DIRECTORY "${image_alpha_contour_prefs_dir}")
file(MAKE_DIRECTORY "${image_alpha_contour_output_dir}")
add_test(NAME image_alpha_contour
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${image_alpha_contour_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_image_alpha_contour.py")
set_tests_properties(image_alpha_contour PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${image_alpha_contour_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;image-contour;phase-4;scripter;undo-redo;persistence"
	PASS_REGULAR_EXPRESSION "IMAGE_ALPHA_CONTOUR_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

set(image_cmyk_export_output_dir "${CMAKE_CURRENT_BINARY_DIR}/output-image-cmyk-export")
file(MAKE_DIRECTORY "${image_cmyk_export_prefs_dir}")
file(MAKE_DIRECTORY "${image_cmyk_export_output_dir}")
add_test(NAME image_cmyk_export
	COMMAND "${SCRIBUS_SCRIPT_TEST_EXECUTABLE}"
		--no-splash
		--prefs "${image_cmyk_export_prefs_dir}"
		--no-gui
		--python-script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_image_cmyk_export.py")
set_tests_properties(image_cmyk_export PROPERTIES
	ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SCRIBUS_TEST_OUTPUT_DIR=${image_cmyk_export_output_dir}"
	FIXTURES_REQUIRED runningheader_test_app
	LABELS "integration;image-color-conversion;phase-4;scripter"
	PASS_REGULAR_EXPRESSION "IMAGE_CMYK_EXPORT_QA_PASSED"
	RUN_SERIAL TRUE
	TIMEOUT 120)

find_program(PDFTOTEXT_EXECUTABLE pdftotext)
if(NOT PDFTOTEXT_EXECUTABLE)
	set_tests_properties(runningheader_masters PROPERTIES DISABLED TRUE)
endif()
