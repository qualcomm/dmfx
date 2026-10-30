function(append value)
  foreach(variable ${ARGN})
    set(${variable}
        "${${variable}} ${value}"
        PARENT_SCOPE)
  endforeach(variable)
endfunction()

# Turn on sanitizers if necessary.
if(LLVM_USE_SANITIZER)
  if(LLVM_ON_UNIX)
    if(LLVM_USE_SANITIZER STREQUAL "Address")
      # append_common_sanitizer_flags()
      append("-fsanitize=address" CMAKE_C_FLAGS CMAKE_CXX_FLAGS)
    elseif(LLVM_USE_SANITIZER STREQUAL "Undefined")
      append(
        "-fsanitize=undefined -fno-sanitize=vptr,function -fno-sanitize-recover=all"
        CMAKE_C_FLAGS
        CMAKE_CXX_FLAGS)
    endif()
  endif()
endif()
