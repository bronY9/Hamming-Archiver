add_executable(
    hamarc
    main.cpp
    lib/argparser.cpp
)

target_compile_features(hamarc PRIVATE cxx_std_20)
