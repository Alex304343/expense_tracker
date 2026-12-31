#include "repository/BudgetRepository.hpp"

#include <SQLiteCpp/SQLiteCpp.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>

#include "business_rules/errors.hpp"
#include "business_rules/repositories/IBudgetRepository.hpp"

#ifndef INIT_SQL_PATH
#error "INIT_SQL_PATH is not defined in CMakeLists.txt"
#endif

namespace {

std::string loadInitSql() {
    std::ifstream file(INIT_SQL_PATH);
    if (!file.is_open())
        return {};
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

class BudgetRepositoryTest : public ::testing::Test {
   protected:
    BudgetRepositoryTest()
            : db_(":memory:", SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE),
              repo_(db_) {}

    void SetUp() override {
        const std::string init_sql = loadInitSql();
        ASSERT_FALSE(init_sql.empty())
            << "Failed to read init.sql from: " << INIT_SQL_PATH;
        db_.exec(init_sql);
    }

    std::int64_t countBudgetRows() const {
        SQLite::Statement query(db_, "SELECT COUNT(*) FROM budget;");
        EXPECT_TRUE(query.executeStep());
        return query.getColumn(0).getInt64();
    }

    SQLite::Database db_;
    repository::BudgetRepository repo_;
};

TEST_F(BudgetRepositoryTest, GetBudgetLimitReturnsNulloptWhenNotSet) {
    EXPECT_EQ(countBudgetRows(), std::int64_t{0});
    EXPECT_EQ(repo_.getBudgetLimit(), std::nullopt);
}

TEST_F(BudgetRepositoryTest, SetBudgetLimitPersistsRowWithIdOne) {
    constexpr std::int64_t kLimit = 1000000;  // 10 000.00 в копейках

    repo_.setLimit(kLimit);

    SQLite::Statement query(db_, "SELECT id, limit_amount FROM budget;");
    ASSERT_TRUE(query.executeStep());
    EXPECT_EQ(query.getColumn(0).getInt64(), std::int64_t{1});
    EXPECT_EQ(query.getColumn(1).getInt64(), kLimit);
    EXPECT_FALSE(query.executeStep());
}

TEST_F(BudgetRepositoryTest, GetBudgetLimitReadsExistingRowWithIdOne) {
    constexpr std::int64_t kLimit = 500000;

    SQLite::Statement insert(
        db_, "INSERT INTO budget (id, limit_amount) VALUES (1, ?);");
    insert.bind(1, kLimit);
    insert.exec();

    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, kLimit);
}

TEST_F(BudgetRepositoryTest, SetAndGetBudgetLimit) {
    constexpr std::int64_t kLimit = 1000000;

    repo_.setLimit(kLimit);

    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, kLimit);
}

TEST_F(BudgetRepositoryTest, SetBudgetLimitOverwritesExistingValue) {
    repo_.setLimit(500000);
    repo_.setLimit(1200000);

    EXPECT_EQ(countBudgetRows(), std::int64_t{1});
    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::int64_t{1200000});
}

TEST_F(BudgetRepositoryTest, SetBudgetLimitMultipleUpdatesKeepLastValue) {
    repo_.setLimit(100);
    repo_.setLimit(2500);
    repo_.setLimit(750);

    EXPECT_EQ(countBudgetRows(), std::int64_t{1});
    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::int64_t{750});
}

TEST_F(BudgetRepositoryTest, SetBudgetLimitToSameValueIsIdempotent) {
    constexpr std::int64_t kLimit = 300000;

    repo_.setLimit(kLimit);
    repo_.setLimit(kLimit);

    EXPECT_EQ(countBudgetRows(), std::int64_t{1});
    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, kLimit);
}

TEST_F(BudgetRepositoryTest, SetBudgetLimitAcceptsMinimumPositiveValue) {
    repo_.setLimit(1);

    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::int64_t{1});
}

TEST_F(BudgetRepositoryTest, SetBudgetLimitAcceptsInt64Max) {
    constexpr std::int64_t kMaxLimit = std::numeric_limits<std::int64_t>::max();

    repo_.setLimit(kMaxLimit);

    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, kMaxLimit);
}

TEST_F(BudgetRepositoryTest, SetBudgetLimitRejectsZeroAndKeepsDbUnchanged) {
    EXPECT_THROW(repo_.setLimit(0), SQLite::Exception);
    EXPECT_EQ(repo_.getBudgetLimit(), std::nullopt);
    EXPECT_EQ(countBudgetRows(), std::int64_t{0});

    repo_.setLimit(100000);
    EXPECT_THROW(repo_.setLimit(0), SQLite::Exception);

    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::int64_t{100000});
}

TEST_F(BudgetRepositoryTest,
       SetBudgetLimitRejectsNegativeValuesAndKeepsPreviousValue) {
    constexpr std::int64_t kInitialLimit = 200000;
    repo_.setLimit(kInitialLimit);

    EXPECT_THROW(repo_.setLimit(-1), SQLite::Exception);
    EXPECT_THROW(repo_.setLimit(-100000), SQLite::Exception);
    EXPECT_THROW(repo_.setLimit(std::numeric_limits<std::int64_t>::min()),
                 SQLite::Exception);

    EXPECT_EQ(countBudgetRows(), std::int64_t{1});
    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, kInitialLimit);
}

TEST_F(BudgetRepositoryTest, LimitPersistsAcrossRepositoryInstances) {
    constexpr std::int64_t kLimit = 900000;

    {
        repository::BudgetRepository writer(db_);
        writer.setLimit(kLimit);
    }

    repository::BudgetRepository reader(db_);
    const std::optional<std::int64_t> result = reader.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, kLimit);
}

TEST_F(BudgetRepositoryTest, ClearLimitDeletesExistingLimit) {
    repo_.setLimit(500000);
    ASSERT_EQ(countBudgetRows(), std::int64_t{1});

    repo_.clearLimit();

    EXPECT_EQ(countBudgetRows(), std::int64_t{0});
    EXPECT_EQ(repo_.getBudgetLimit(), std::nullopt);
}

TEST_F(BudgetRepositoryTest, ClearLimitThrowsWhenNotSet) {
    EXPECT_THROW(repo_.clearLimit(), domain::BudgetLimitNotSet);

    repo_.setLimit(500000);
    repo_.clearLimit();
    EXPECT_THROW(repo_.clearLimit(), domain::BudgetLimitNotSet);
}

TEST_F(BudgetRepositoryTest, SetLimitWorksAfterClearLimit) {
    repo_.setLimit(500000);
    repo_.clearLimit();
    repo_.setLimit(750000);

    EXPECT_EQ(countBudgetRows(), std::int64_t{1});
    const std::optional<std::int64_t> result = repo_.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::int64_t{750000});
}

TEST_F(BudgetRepositoryTest, WorksThroughIBudgetRepositoryInterface) {
    domain::IBudgetRepository& interface_ref = repo_;

    EXPECT_EQ(interface_ref.getBudgetLimit(), std::nullopt);
    interface_ref.setLimit(420000);

    const std::optional<std::int64_t> result = interface_ref.getBudgetLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::int64_t{420000});

    interface_ref.clearLimit();
    EXPECT_EQ(interface_ref.getBudgetLimit(), std::nullopt);
}

TEST(BudgetRepositoryWithoutSchemaTest, ThrowsWhenBudgetTableMissing) {
    SQLite::Database db(":memory:",
                        SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE);
    repository::BudgetRepository repo(db);

    EXPECT_THROW(repo.setLimit(10000), SQLite::Exception);
    EXPECT_THROW(repo.clearLimit(), domain::StorageError);
    EXPECT_THROW(static_cast<void>(repo.getBudgetLimit()), SQLite::Exception);
}

}  // namespace