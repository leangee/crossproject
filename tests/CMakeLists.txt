find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)

enable_testing()

add_executable(test_shoppinglistmodel
    test_shoppinglistmodel.cpp
    ../shoppinglistmodel.cpp
    ../shoppinglistmodel.h
)
target_include_directories(test_shoppinglistmodel PRIVATE ..)
target_link_libraries(test_shoppinglistmodel PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Test
)
add_test(NAME ShoppingListModelTests COMMAND test_shoppinglistmodel)

add_executable(test_dataimporter
    test_dataimporter.cpp
    ../dataimporter.cpp
    ../dataimporter.h
)
target_include_directories(test_dataimporter PRIVATE ..)
target_link_libraries(test_dataimporter PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Test
)
add_test(NAME DataImporterTests COMMAND test_dataimporter)

add_executable(test_database
    test_database.cpp
)
target_link_libraries(test_database PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Sql
    Qt${QT_VERSION_MAJOR}::Test
)
add_test(NAME SQLiteTests COMMAND test_database)
