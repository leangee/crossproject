find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)

enable_testing()

add_executable(test_shoppinglistmodel
    test_shoppinglistmodel.cpp
    ../src/models/shoppinglistmodel.cpp
    ../src/models/shoppinglistmodel.h
)
target_include_directories(test_shoppinglistmodel PRIVATE ../src/models)
target_link_libraries(test_shoppinglistmodel PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Test
)
add_test(NAME ShoppingListModelTests COMMAND test_shoppinglistmodel)

add_executable(test_dataimporter
    test_dataimporter.cpp
    ../src/services/dataimporter.cpp
    ../src/services/dataimporter.h
)
target_include_directories(test_dataimporter PRIVATE ../src/services)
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


add_executable(test_shoppinglistrepository
    test_shoppinglistrepository.cpp
    ../src/storage/shoppinglistrepository.cpp
    ../src/storage/shoppinglistrepository.h
)
target_include_directories(test_shoppinglistrepository PRIVATE ../src/storage)
target_link_libraries(test_shoppinglistrepository PRIVATE
    Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Sql Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME ShoppingListRepositoryTests COMMAND test_shoppinglistrepository)


add_executable(test_remindermanager
    test_remindermanager.cpp
    ../src/services/remindermanager.cpp
    ../src/services/remindermanager.h
)
target_include_directories(test_remindermanager PRIVATE ../src/services)
target_link_libraries(test_remindermanager PRIVATE
    Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME ReminderManagerTests COMMAND test_remindermanager)
