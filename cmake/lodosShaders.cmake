# lodosCompileShaders(<target> <shader source directory>)
# Compiles every *.vert and *.frag file in the directory to build/shaders/<name>.spv
# and makes <target> depend on them.
function(lodosCompileShaders targetname shadersourcedirectory)
    find_program(GLSLC glslc REQUIRED)
    set(shaderoutputdirectory ${CMAKE_BINARY_DIR}/shaders)
    file(MAKE_DIRECTORY ${shaderoutputdirectory})
    file(GLOB shadersources CONFIGURE_DEPENDS ${shadersourcedirectory}/*.vert ${shadersourcedirectory}/*.frag)

    set(shaderoutputs)
    foreach(shadersource ${shadersources})
        get_filename_component(shadername ${shadersource} NAME)
        set(shaderoutput ${shaderoutputdirectory}/${shadername}.spv)
        add_custom_command(
            OUTPUT ${shaderoutput}
            COMMAND ${GLSLC} ${shadersource} -o ${shaderoutput}
            DEPENDS ${shadersource}
            COMMENT "Compiling shader ${shadername}"
            VERBATIM
        )
        list(APPEND shaderoutputs ${shaderoutput})
    endforeach()

    add_custom_target(${targetname}shaders DEPENDS ${shaderoutputs})
    add_dependencies(${targetname} ${targetname}shaders)
endfunction()
