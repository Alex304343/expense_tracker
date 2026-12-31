#include "business_rules/services/BudgetService.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <optional>
#include <string>

#include "business_rules/errors.hpp"
#include "business_rules/repositories/IBudgetRepository.hpp"

namespace {

class BudgetRepositoryFake : public domain::IBudgetRepository {
   public:
    void setLimit(std::int64_t limit_amount) override {
        ++set_limit_calls;
        if (throw_on_set.has_value())
            throw *throw_on_set;
        limit = limit_amount;
    }

    void clearLimit() override {
        ++clear_limit_calls;
        if (throw_on_clear.has_value())
            throw *throw_on_clear;
        if (!limit.has_value())
            throw domain::BudgetLimitNotSet();
        limit.reset();
    }

    std::optional<std::int64_t> getLimit() const override {
        ++get_limit_calls;
        if (throw_on_get.has_value())
            throw *throw_on_get;
        return limit;
    }

    std::optional<std::int64_t> limit;
    int set_limit_calls = 0;
    int clear_limit_calls = 0;
    mutable int get_limit_calls = 0;
    std::optional<domain::StorageError> throw_on_set;
    std::optional<domain::StorageError> throw_on_clear;
    std::optional<domain::StorageError> throw_on_get;
};

class BudgetServiceTest : public ::testing::Test {
   protected:
    BudgetServiceTest() : service_(repo_) {}

    BudgetRepositoryFake repo_;
    domain::BudgetService service_;
};

TEST_F(BudgetServiceTest, GetLimitReturnsNulloptWhenNotSet) {
    EXPECT_EQ(service_.getLimit(), std::nullopt);
    EXPECT_EQ(repo_.get_limit_calls, 1);
}

TEST_F(BudgetServiceTest, SetAndGetLimitStoresValueInRepository) {
    constexpr std::int64_t kLimit = 1000000;  // 10 000.00 в копейках

    service_.setLimit(kLimit);

    EXPECT_EQ(repo_.set_limit_calls, 1);
    EXPECT_EQ(repo_.limit, std::optional<std::int64_t>{kLimit});

    const std::optional<std::int64_t> result = service_.getLimit();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, kLimit);
    EXPECT_EQ(repo_.get_limit_calls, 1);
}

TEST_F(BudgetServiceTest, SetLimitOverwritesExistingValue) {
    service_.setLimit(500000);
    service_.setLimit(1200000);

    EXPECT_EQ(repo_.set_limit_calls, 2);
    EXPECT_EQ(service_.getLimit(), std::optional<std::int64_t>{1200000});
}

TEST_F(BudgetServiceTest, SetLimitAcceptsBoundaryPositiveValues) {
    service_.setLimit(1);
    EXPECT_EQ(service_.getLimit(), std::optional<std::int64_t>{1});

    constexpr std::int64_t kMaxLimit = std::numeric_limits<std::int64_t>::max();
    service_.setLimit(kMaxLimit);
    EXPECT_EQ(service_.getLimit(), std::optional<std::int64_t>{kMaxLimit});
    EXPECT_EQ(repo_.set_limit_calls, 2);
}

TEST_F(BudgetServiceTest,
       SetLimitThrowsInvalidBudgetAmountForZeroWithoutCallingRepository) {
    try {
        service_.setLimit(0);
        FAIL() << "Expected domain::InvalidBudgetAmount";
    } catch (const domain::InvalidBudgetAmount& e) {
        const std::string message = e.what();
        EXPECT_NE(message.find("0"), std::string::npos)
            << "Unexpected error message: " << message;
    }

    EXPECT_EQ(repo_.set_limit_calls, 0);
    EXPECT_EQ(repo_.limit, std::nullopt);
}

TEST_F(BudgetServiceTest,
       SetLimitThrowsInvalidBudgetAmountForNegativeAndKeepsPreviousValue) {
    constexpr std::int64_t kInitialLimit = 300000;
    service_.setLimit(kInitialLimit);
    ASSERT_EQ(repo_.set_limit_calls, 1);

    EXPECT_THROW(service_.setLimit(-1), domain::InvalidBudgetAmount);
    EXPECT_THROW(service_.setLimit(-100000), domain::InvalidBudgetAmount);
    EXPECT_THROW(service_.setLimit(std::numeric_limits<std::int64_t>::min()),
                 domain::InvalidBudgetAmount);

    EXPECT_EQ(repo_.set_limit_calls, 1);
    EXPECT_EQ(repo_.limit, std::optional<std::int64_t>{kInitialLimit});
}

TEST_F(BudgetServiceTest, ClearLimitRemovesExistingLimit) {
    service_.setLimit(500000);

    service_.clearLimit();

    EXPECT_EQ(repo_.clear_limit_calls, 1);
    EXPECT_EQ(repo_.limit, std::nullopt);
    EXPECT_EQ(service_.getLimit(), std::nullopt);
}

TEST_F(BudgetServiceTest, ClearLimitPropagatesBudgetLimitNotSet) {
    EXPECT_THROW(service_.clearLimit(), domain::BudgetLimitNotSet);
    EXPECT_EQ(repo_.clear_limit_calls, 1);

    service_.setLimit(500000);
    service_.clearLimit();
    EXPECT_THROW(service_.clearLimit(), domain::BudgetLimitNotSet);
    EXPECT_EQ(repo_.clear_limit_calls, 3);
}

TEST_F(BudgetServiceTest, SetLimitWorksAfterClearLimit) {
    service_.setLimit(500000);
    service_.clearLimit();
    service_.setLimit(750000);

    EXPECT_EQ(service_.getLimit(), std::optional<std::int64_t>{750000});
}

TEST_F(BudgetServiceTest, PropagatesStorageErrorsFromRepository) {
    repo_.throw_on_set = domain::StorageError("write failed");
    EXPECT_THROW(service_.setLimit(10000), domain::StorageError);
    EXPECT_EQ(repo_.set_limit_calls, 1);

    repo_.throw_on_get = domain::StorageError("read failed");
    EXPECT_THROW(static_cast<void>(service_.getLimit()), domain::StorageError);
    EXPECT_EQ(repo_.get_limit_calls, 1);

    repo_.throw_on_clear = domain::StorageError("delete failed");
    EXPECT_THROW(service_.clearLimit(), domain::StorageError);
    EXPECT_EQ(repo_.clear_limit_calls, 1);
}

}  // namespace