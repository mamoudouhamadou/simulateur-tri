# Active un ensemble strict d'avertissements sur une cible.
# Avec TRI_AVERTISSEMENTS_ERREURS=ON (préréglages et CI), tout avertissement bloque la compilation.
function(tri_activer_avertissements cible)
    if(MSVC)
        target_compile_options(${cible} PRIVATE
            /W4 /permissive- /utf-8
            $<$<BOOL:${TRI_AVERTISSEMENTS_ERREURS}>:/WX>)
    else()
        target_compile_options(${cible} PRIVATE
            -Wall -Wextra -Wpedantic
            -Wconversion -Wsign-conversion
            -Wshadow -Wold-style-cast -Wnon-virtual-dtor
            -Wimplicit-fallthrough
            $<$<BOOL:${TRI_AVERTISSEMENTS_ERREURS}>:-Werror>)
    endif()
endfunction()
