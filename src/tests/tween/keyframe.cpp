#include <catch2/catch_test_macros.hpp>
#include <tweeny/tweeny.h>

#include <vector>

TEST_CASE("keyframe() - starts at 0", "[tween][keyframe]") {
  auto t = tweeny::from(0)
             .to(50).during(30U)
             .to(100).during(30U)
             .build();

  REQUIRE(t.keyframe() == 0);
}

TEST_CASE("keyframe() - follows step forward and backward", "[tween][keyframe]") {
  auto t = tweeny::from(0)
             .to(50).during(30U)
             .to(100).during(30U)
             .build();

  t.step(29);
  REQUIRE(t.keyframe() == 0);

  t.step(1);
  REQUIRE(t.keyframe() == 1);

  t.step(15);
  REQUIRE(t.keyframe() == 1);

  t.step(-16);
  REQUIRE(t.keyframe() == 0);
}

TEST_CASE("keyframe() - is the last keyframe at the end", "[tween][keyframe]") {
  auto t = tweeny::from(0)
             .to(50).during(30U)
             .to(100).during(30U)
             .build();

  t.step(60);
  REQUIRE(t.keyframe() == 2);

  t.step(100);
  REQUIRE(t.keyframe() == 2);
}

TEST_CASE("keyframe() - follows seek", "[tween][keyframe][seek]") {
  auto t = tweeny::from(0)
             .to(50).during(30U)
             .to(100).during(30U)
             .build();

  t.seek(45U);
  REQUIRE(t.keyframe() == 1);

  t.seek(10U);
  REQUIRE(t.keyframe() == 0);
}

TEST_CASE("keyframe() - matches jump target", "[tween][keyframe][jump]") {
  auto t = tweeny::from(0)
             .to(50).during(30U)
             .to(100).during(30U)
             .build();

  for (std::size_t k = 0; k < 3; ++k) {
    t.jump(k);
    REQUIRE(t.keyframe() == k);
  }
}

TEST_CASE("keyframe() - is up to date inside step callbacks", "[tween][keyframe][events]") {
  auto t = tweeny::from(0)
             .to(50).during(10U)
             .to(100).during(40U)
             .build();

  std::vector<std::size_t> seen;
  t.on(tweeny::event::step, [&seen](auto & tween) {
    seen.push_back(tween.keyframe());
    return tweeny::event::response::ok;
  });

  t.step(5);
  t.step(5);
  t.step(20);
  t.step(-25);

  REQUIRE(seen == std::vector<std::size_t>{0, 1, 1, 0});
}

TEST_CASE("keyframe() - handles zero-duration duplicate positions across step and seek", "[tween][keyframe]") {
  auto t = tweeny::from(0)
             .to(10).during(10U)
             .to(20).during(0U)
             .to(30).during(0U)
             .to(40).during(10U)
             .build();

  REQUIRE(t.keyframe() == 0);

  // Step forward across the duplicate positions at frame 10
  t.step(9);
  REQUIRE(t.keyframe() == 0);
  REQUIRE(t.peek() == 9);

  t.step(1);
  REQUIRE(t.keyframe() == 3);
  REQUIRE(t.peek() == 30);

  t.step(5);
  REQUIRE(t.keyframe() == 3);
  REQUIRE(t.peek() == 35);

  t.step(5);
  REQUIRE(t.keyframe() == 4);
  REQUIRE(t.peek() == 40);

  // Overshoot past the end and step back into prior segments
  t.step(50);
  REQUIRE(t.keyframe() == 4);
  REQUIRE(t.peek() == 40);

  t.step(-55);
  REQUIRE(t.keyframe() == 3);
  REQUIRE(t.peek() == 35);

  t.step(-10);
  REQUIRE(t.keyframe() == 0);
  REQUIRE(t.peek() == 5);

  // Seek directly onto duplicate boundary and compare against peek(frame)
  REQUIRE(t.seek(10U) == t.peek(10U));
  REQUIRE(t.keyframe() == 3);

  REQUIRE(t.seek(15U) == t.peek(15U));
  REQUIRE(t.keyframe() == 3);
}

TEST_CASE("keyframe() - handles multi-segment steps and zero-step no-ops", "[tween][keyframe]") {
  auto t = tweeny::from(0)
             .to(10).during(10U)
             .to(20).during(10U)
             .to(30).during(10U)
             .to(40).during(10U)
             .build();

  // Stay in current segment (hint fast path)
  REQUIRE(t.step(0) == 0);
  REQUIRE(t.keyframe() == 0);

  // Advance into adjacent segment (hint + 1 fast path)
  REQUIRE(t.step(15) == 15);
  REQUIRE(t.keyframe() == 1);

  // Advance across multiple segments (fallback scan)
  REQUIRE(t.step(20) == 35);
  REQUIRE(t.keyframe() == 3);

  // Step backward across segments
  REQUIRE(t.step(-25) == 10);
  REQUIRE(t.keyframe() == 1);
}
