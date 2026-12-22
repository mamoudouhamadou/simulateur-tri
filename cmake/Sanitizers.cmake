# Instrumente tout le projet (dépendances comprises) avec les sanitizers
# AddressSanitizer et UndefinedBehaviorSanitizer (GCC et Clang).
#
# - ASan : débordements de tableau, utilisation après libération, double
#   libération, fuites de mémoire.
# - UBSan : comportements indéfinis (débordement d'entier signé, décalage
#   invalide, conversion hors bornes, pointeur nul…).
#
# Appliqué avec add_compile_options / add_link_options, avant la création des
# cibles : GoogleTest est instrumenté lui aussi, ce qui évite les faux
# positifs d'ASan liés à un mélange de code instrumenté et non instrumenté.
function(tri_activer_sanitizers)
    if(MSVC)
        message(FATAL_ERROR "TRI_SANITIZERS est prévu pour GCC et Clang (Linux).")
    endif()
    set(options
        -fsanitize=address,undefined
        # Arrêter au premier comportement indéfini, au lieu d'un simple message :
        # un test qui en déclenche un échoue.
        -fno-sanitize-recover=all
        # Piles d'appels lisibles dans les rapports.
        -fno-omit-frame-pointer)
    add_compile_options(${options})
    add_link_options(-fsanitize=address,undefined)
    # Vérification des bornes dans la bibliothèque standard de GCC
    # (operator[] de std::vector, std::array, etc.).
    add_compile_definitions(_GLIBCXX_ASSERTIONS)
endfunction()
