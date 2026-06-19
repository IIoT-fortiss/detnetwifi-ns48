check_include_file_cxx(stdint.h HAVE_STDINT_H)
if(HAVE_STDINT_H)
    add_definitions(-DHAVE_STDINT_H)
endif()

set(examples_as_tests_sources)
if(${ENABLE_EXAMPLES})
    set(examples_as_tests_sources    
        #test/tsnwifi-examples-test-suite.cc
        )
endif()    

build_lib(
    LIBNAME tsnwifi
    SOURCE_FILES model/tsnwifi.cc
                 helper/tsnwifi-helper.cc 
		  model/send-action-frame-application.cc
	          model/sleep-cycle-application.cc
    	 	  model/Sta-priority.cc
    		  model/switch-trace-application.cc
    		  model/wifi-setup.cc
    		  helper/ftm_sync.cc
    		  helper/ftm_selection.cc


    HEADER_FILES model/tsnwifi.h
                 helper/tsnwifi-helper.h
		 model/send-action-frame-application.h
	         model/sleep-cycle-application.h
                 model/Sta-priority.h
                 model/switch-trace-application.h
                 model/wifi-setup.h
                 helper/ftm_sync.h
                 helper/ftm_selection.h

    LIBRARIES_TO_LINK 
         ${libcore} 
	 ${libnetwork} 
	 ${libpropagation} 
	 ${libenergy}
         ${libspectrum} 
	 ${libcore} 
	 ${libmobility}
	 ${libwifi}
         ${libclock}
         
    TEST_SOURCES test/tsnwifi-test-suite.cc
                 ${examples_as_tests_sources}
)
    
