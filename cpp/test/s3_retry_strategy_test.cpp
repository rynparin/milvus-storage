#include <gtest/gtest.h>

#include "milvus-storage/filesystem/s3/s3_options.h"

namespace milvus_storage::test {

using Detail = S3RetryStrategy::AWSErrorDetail;

static Detail MakeDetail(const std::string& exception_name, bool should_retry) {
  Detail d;
  d.error_type = 0;
  d.exception_name = exception_name;
  d.should_retry = should_retry;
  return d;
}

TEST(ThrottleRetryStrategyTest, RetriesThrottlingNames) {
  auto s = S3RetryStrategy::GetThrottleRetryStrategy(8, 200, 3000);
  EXPECT_TRUE(s->ShouldRetry(MakeDetail("TooManyRequest", false), 0));
  EXPECT_TRUE(s->ShouldRetry(MakeDetail("TooManyRequests", false), 0));
  EXPECT_TRUE(s->ShouldRetry(MakeDetail("SlowDown", false), 0));
}

TEST(ThrottleRetryStrategyTest, FallsBackToShouldRetry) {
  auto s = S3RetryStrategy::GetThrottleRetryStrategy(8, 200, 3000);
  EXPECT_FALSE(s->ShouldRetry(MakeDetail("AccessDenied", false), 0));
  EXPECT_TRUE(s->ShouldRetry(MakeDetail("InternalError", true), 0));
}

TEST(ThrottleRetryStrategyTest, StopsAtMaxAttempts) {
  auto s = S3RetryStrategy::GetThrottleRetryStrategy(8, 200, 3000);
  EXPECT_TRUE(s->ShouldRetry(MakeDetail("TooManyRequest", false), 6));
  EXPECT_FALSE(s->ShouldRetry(MakeDetail("TooManyRequest", false), 7));
}

TEST(ThrottleRetryStrategyTest, DelayIsCappedWithJitter) {
  auto s = S3RetryStrategy::GetThrottleRetryStrategy(8, 200, 3000);
  auto d = MakeDetail("TooManyRequest", false);
  for (int i = 0; i < 100; ++i) {
    auto first = s->CalculateDelayBeforeNextRetry(d, 0);
    EXPECT_GE(first, 100);
    EXPECT_LE(first, 200);
    auto late = s->CalculateDelayBeforeNextRetry(d, 7);
    EXPECT_GE(late, 1500);
    EXPECT_LE(late, 3000);
  }
}

}  // namespace milvus_storage::test
