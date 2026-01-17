#include <gtest/gtest.h>
#include <dsp/polar/operations.hpp>
#include <cmath>
#include <random>

namespace dsp::polar::test {

    class PolarOperationsTest : public ::testing::Test {
    protected:
        static constexpr double PI = PolarTraits<double>::PI;
        static constexpr double EPSILON = PolarTraits<double>::EPSILON;
        static constexpr double MIN_MAG = PolarTraits<double>::MIN_MAGNITUDE;
        static constexpr double MAX_MAG = PolarTraits<double>::MAX_MAGNITUDE;

        bool areRectangularFormsClose(const RectangularForm<double>& a,
            const RectangularForm<double>& b,
            double tolerance = EPSILON) {
            return std::abs(a.real - b.real) <= tolerance &&
                std::abs(a.imag - b.imag) <= tolerance;
        }

        bool arePolarValuesClose(const PolarValue<double>& a,
            const PolarValue<double>& b,
            double tolerance = EPSILON) {
            if (a.isZero() || b.isZero()) {
                return a.isZero() && b.isZero();
            }

            bool magClose = std::abs(a.getMagnitude() - b.getMagnitude()) <=
                tolerance * std::max(a.getMagnitude(), b.getMagnitude());

            double phaseDiff = std::fmod(a.getPhase() - b.getPhase(), 2 * PI);
            if (phaseDiff > PI) phaseDiff -= 2 * PI;
            else if (phaseDiff <= -PI) phaseDiff += 2 * PI;

            return magClose && std::abs(phaseDiff) <= tolerance;
        }

        static PolarDouble randomPolar(double maxMag = 1000.0) {
            static std::random_device rd;
            static std::mt19937 gen(rd());
            static std::uniform_real_distribution<double> mag_dist(0.0, maxMag);
            static std::uniform_real_distribution<double> phase_dist(-PI, PI);
            return PolarDouble(mag_dist(gen), phase_dist(gen));
        }
    };

    // Conversion Tests
    TEST_F(PolarOperationsTest, RectangularToPolarConversion) {
        // Basic conversions
        EXPECT_TRUE(arePolarValuesClose(
            toPolar(RectangularForm<double>{1.0, 0.0}),
            PolarValue<double>(1.0, 0.0)
        ));

        EXPECT_TRUE(arePolarValuesClose(
            toPolar(RectangularForm<double>{0.0, 1.0}),
            PolarValue<double>(1.0, PI / 2)
        ));

        // Zero case
        EXPECT_TRUE(arePolarValuesClose(
            toPolar(RectangularForm<double>{0.0, 0.0}),
            PolarValue<double>(0.0, 0.0)
        ));

        // 45-degree case
        auto val45 = toPolar(RectangularForm<double>{1.0, 1.0});
        EXPECT_NEAR(val45.getMagnitude(), std::sqrt(2.0), EPSILON);
        EXPECT_NEAR(val45.getPhase(), PI / 4, EPSILON);
    }

    TEST_F(PolarOperationsTest, PolarToRectangularConversion) {
        // Basic conversions
        EXPECT_TRUE(areRectangularFormsClose(
            toRectangular(PolarValue<double>(1.0, 0.0)),
            RectangularForm<double>{1.0, 0.0}
        ));

        EXPECT_TRUE(areRectangularFormsClose(
            toRectangular(PolarValue<double>(1.0, PI / 2)),
            RectangularForm<double>{0.0, 1.0}
        ));

        // Zero magnitude
        EXPECT_TRUE(areRectangularFormsClose(
            toRectangular(PolarValue<double>(0.0, PI / 4)),
            RectangularForm<double>{0.0, 0.0}
        ));
    }

    TEST_F(PolarOperationsTest, ConversionRoundTrip) {
        std::vector<double> angles = { 0.0, PI / 6, PI / 4, PI / 3, PI / 2, PI };
        std::vector<double> magnitudes = { 0.0, 0.5, 1.0, 2.0 };

        for (double mag : magnitudes) {
            for (double angle : angles) {
                PolarValue<double> original(mag, angle);
                auto rectangular = toRectangular(original);
                auto roundTrip = toPolar(rectangular);
                EXPECT_TRUE(arePolarValuesClose(original, roundTrip))
                    << "Failed at magnitude=" << mag << ", angle=" << angle;
            }
        }
    }

    // Core Operation Tests
    TEST_F(PolarOperationsTest, MultiplicationBasic) {
        PolarDouble a(2.0, PI / 4);
        PolarDouble b(3.0, PI / 3);
        auto result = PolarOperations<double>::multiply(a, b);

        EXPECT_NEAR(result.getMagnitude(), 6.0, EPSILON);
        EXPECT_NEAR(result.getPhase(), 7 * PI / 12, EPSILON);
    }

    TEST_F(PolarOperationsTest, MultiplicationWithZero) {
        PolarDouble a(2.0, PI / 4);
        PolarDouble zero;
        auto result = PolarOperations<double>::multiply(a, zero);
        EXPECT_TRUE(result.isZero());
    }

    TEST_F(PolarOperationsTest, DivisionBasic) {
        PolarDouble a(6.0, PI / 2);
        PolarDouble b(2.0, PI / 6);
        auto result = PolarOperations<double>::divide(a, b);

        EXPECT_NEAR(result.getMagnitude(), 3.0, EPSILON);
        EXPECT_NEAR(result.getPhase(), PI / 3, EPSILON);
    }

    TEST_F(PolarOperationsTest, DivisionByZero) {
        PolarDouble a(1.0, 0.0);
        PolarDouble zero;
        EXPECT_THROW(PolarOperations<double>::divide(a, zero), PolarError);
    }

    // Addition and Subtraction Tests
    TEST_F(PolarOperationsTest, Addition) {
        // Test adding opposite-phase vectors
        auto sum = PolarOperations<double>::add(
            PolarValue<double>(1.0, 0.0),
            PolarValue<double>(1.0, PI)
        );
        
        // Use relative tolerance for magnitude comparison
        double tolerance = std::max(sum.getMagnitude(), 1.0) * PolarTraits<double>::EPSILON * 100.0;
        EXPECT_NEAR(sum.getMagnitude(), 0.0, tolerance) 
            << "Sum magnitude should be effectively zero";
    }

    TEST_F(PolarOperationsTest, Subtraction) {
        // Orthogonal values
        auto diff = PolarOperations<double>::subtract(
            PolarValue<double>(1.0, 0.0),
            PolarValue<double>(1.0, PI / 2)
        );

        // Magnitude check remains the same
        EXPECT_NEAR(diff.getMagnitude(), std::sqrt(2.0), EPSILON);

        // Phase check should account for the correct quadrant (-π/4 is correct)
        EXPECT_NEAR(diff.getPhase(), -PI / 4, EPSILON)
            << "Phase should be -45 degrees (vector pointing southeast)";
    }

    // Special Operations Tests
    TEST_F(PolarOperationsTest, MultiplyConjugate) {
        PolarDouble a(2.0, PI / 4);
        PolarDouble b(3.0, PI / 3);
        auto result = PolarOperations<double>::multiplyConjugate(a, b);

        EXPECT_NEAR(result.getMagnitude(), 6.0, EPSILON);
        EXPECT_NEAR(result.getPhase(), PI / 4 - PI / 3, EPSILON);
    }

    TEST_F(PolarOperationsTest, Rotation) {
        PolarDouble original(1.0, 0.0);

        // 90-degree rotation
        auto rotated = PolarOperations<double>::rotate(original, PI / 2);
        EXPECT_NEAR(rotated.getMagnitude(), 1.0, EPSILON);
        EXPECT_NEAR(rotated.getPhase(), PI / 2, EPSILON);

        // Full rotation
        rotated = PolarOperations<double>::rotate(original, 2 * PI);
        EXPECT_TRUE(arePolarValuesClose(rotated, original));
    }

    TEST_F(PolarOperationsTest, Scaling) {
        PolarDouble value(2.0, PI / 4);
        auto scaled = PolarOperations<double>::scale(value, -2.0);

        // Magnitude check
        EXPECT_NEAR(scaled.getMagnitude(), 4.0, EPSILON);

        // Phase check should handle wraparound
        // 5π/4 and -3π/4 are equivalent angles
        double expected_phase = -3 * PI / 4; // Canonical form in [-π, π]
        
        // Compare phases accounting for 2π periodicity
        double phase_diff = std::fmod(std::abs(scaled.getPhase() - expected_phase), 2 * PI);
        phase_diff = std::min(phase_diff, 2 * PI - phase_diff);
        EXPECT_NEAR(phase_diff, 0.0, EPSILON)
            << "Phases should be equivalent modulo 2π";
    }

    // Property-Based Tests
    TEST_F(PolarOperationsTest, MultiplicationProperties) {
        for (int i = 0; i < 100; ++i) {
            auto a = randomPolar();
            auto b = randomPolar();
            auto c = randomPolar();

            // Associativity: (a * b) * c == a * (b * c)
            auto result1 = PolarOperations<double>::multiply(
                PolarOperations<double>::multiply(a, b), c);
            auto result2 = PolarOperations<double>::multiply(
                a, PolarOperations<double>::multiply(b, c));
            EXPECT_TRUE(arePolarValuesClose(result1, result2));

            // Identity: a * 1 == a
            auto identity = PolarDouble(1.0, 0.0);
            auto result3 = PolarOperations<double>::multiply(a, identity);
            EXPECT_TRUE(arePolarValuesClose(result3, a));

            // Zero property: a * 0 == 0
            auto zero = PolarDouble();
            auto result4 = PolarOperations<double>::multiply(a, zero);
            EXPECT_TRUE(result4.isZero());
        }
    }

    // Operator Tests
    TEST_F(PolarOperationsTest, OperatorOverloads) {
        PolarDouble a(2.0, PI / 4);
        PolarDouble b(3.0, PI / 3);

        // Test operator+
        auto sum = a + b;
        auto expectedSum = PolarOperations<double>::add(a, b);
        EXPECT_TRUE(arePolarValuesClose(sum, expectedSum));

        // Test operator-
        auto diff = a - b;
        auto expectedDiff = PolarOperations<double>::subtract(a, b);
        EXPECT_TRUE(arePolarValuesClose(diff, expectedDiff));

        // Test operator*
        auto prod = a * b;
        auto expectedProd = PolarOperations<double>::multiply(a, b);
        EXPECT_TRUE(arePolarValuesClose(prod, expectedProd));

        // Test operator/
        auto quot = a / b;
        auto expectedQuot = PolarOperations<double>::divide(a, b);
        EXPECT_TRUE(arePolarValuesClose(quot, expectedQuot));

        // Test scalar operators
        auto scaledRight = a * 2.0;
        auto scaledLeft = 2.0 * a;
        auto expectedScaled = PolarOperations<double>::scale(a, 2.0);
        EXPECT_TRUE(arePolarValuesClose(scaledRight, expectedScaled));
        EXPECT_TRUE(arePolarValuesClose(scaledLeft, expectedScaled));
    }

    // ========== Conjugate Operation Tests ==========
    TEST_F(PolarOperationsTest, ConjugateBasic) {
        PolarDouble value(2.0, PI / 4);
        auto result = PolarOperations<double>::conjugate(value);

        EXPECT_NEAR(result.getMagnitude(), 2.0, EPSILON);
        EXPECT_NEAR(result.getPhase(), -PI / 4, EPSILON);
    }

    TEST_F(PolarOperationsTest, ConjugateZero) {
        PolarDouble zero;
        auto result = PolarOperations<double>::conjugate(zero);

        EXPECT_TRUE(result.isZero());
        EXPECT_EQ(result.getPhase(), 0.0);
    }

    TEST_F(PolarOperationsTest, ConjugateDoubleApplication) {
        // conjugate(conjugate(x)) == x
        for (int i = 0; i < 50; ++i) {
            auto original = randomPolar();
            auto conjugated = PolarOperations<double>::conjugate(original);
            auto doubleConjugated = PolarOperations<double>::conjugate(conjugated);

            EXPECT_TRUE(arePolarValuesClose(original, doubleConjugated))
                << "conjugate(conjugate(x)) should equal x";
        }
    }

    // ========== Reciprocal Operation Tests ==========
    TEST_F(PolarOperationsTest, ReciprocalBasic) {
        PolarDouble value(2.0, PI / 3);
        auto result = PolarOperations<double>::reciprocal(value);

        EXPECT_NEAR(result.getMagnitude(), 0.5, EPSILON);
        EXPECT_NEAR(result.getPhase(), -PI / 3, EPSILON);
    }

    TEST_F(PolarOperationsTest, ReciprocalZeroThrows) {
        PolarDouble zero;
        EXPECT_THROW(PolarOperations<double>::reciprocal(zero), PolarError);
    }

    TEST_F(PolarOperationsTest, ReciprocalInverse) {
        // x * reciprocal(x) == 1 (identity)
        for (int i = 0; i < 50; ++i) {
            auto value = randomPolar();
            if (value.isZero()) continue;  // Skip zero values

            auto recip = PolarOperations<double>::reciprocal(value);
            auto product = PolarOperations<double>::multiply(value, recip);

            // Should be identity: magnitude 1, phase 0
            EXPECT_NEAR(product.getMagnitude(), 1.0, EPSILON * 100)
                << "x * reciprocal(x) should have magnitude 1";

            // Phase should be near 0 (or equivalent)
            double phaseDiff = std::fmod(std::abs(product.getPhase()), 2 * PI);
            phaseDiff = std::min(phaseDiff, 2 * PI - phaseDiff);
            EXPECT_NEAR(phaseDiff, 0.0, EPSILON * 100)
                << "x * reciprocal(x) should have phase 0";
        }
    }

    // ========== Float Template Tests ==========
    TEST_F(PolarOperationsTest, FloatConversions) {
        using PolarF = PolarValue<float>;
        using OpsF = PolarOperations<float>;
        constexpr float PI_F = PolarTraits<float>::PI;

        // Rectangular to polar
        auto polar = OpsF::toPolar(RectangularForm<float>{1.0f, 1.0f});
        EXPECT_NEAR(polar.getMagnitude(), std::sqrt(2.0f), 1e-5f);
        EXPECT_NEAR(polar.getPhase(), PI_F / 4, 1e-5f);

        // Polar to rectangular
        auto rect = OpsF::toRectangular(PolarF(1.0f, PI_F / 2));
        EXPECT_NEAR(rect.real, 0.0f, 1e-5f);
        EXPECT_NEAR(rect.imag, 1.0f, 1e-5f);
    }

    TEST_F(PolarOperationsTest, FloatArithmetic) {
        using PolarF = PolarValue<float>;
        using OpsF = PolarOperations<float>;
        constexpr float PI_F = PolarTraits<float>::PI;

        PolarF a(2.0f, PI_F / 4);
        PolarF b(3.0f, PI_F / 3);

        // Multiplication
        auto prod = OpsF::multiply(a, b);
        EXPECT_NEAR(prod.getMagnitude(), 6.0f, 1e-5f);
        EXPECT_NEAR(prod.getPhase(), 7 * PI_F / 12, 1e-4f);

        // Division
        auto quot = OpsF::divide(a, b);
        EXPECT_NEAR(quot.getMagnitude(), 2.0f / 3.0f, 1e-5f);
    }

    TEST_F(PolarOperationsTest, FloatSpecialOperations) {
        using PolarF = PolarValue<float>;
        using OpsF = PolarOperations<float>;
        constexpr float PI_F = PolarTraits<float>::PI;

        PolarF value(2.0f, PI_F / 4);

        // Conjugate
        auto conj = OpsF::conjugate(value);
        EXPECT_NEAR(conj.getMagnitude(), 2.0f, 1e-5f);
        EXPECT_NEAR(conj.getPhase(), -PI_F / 4, 1e-5f);

        // Reciprocal
        auto recip = OpsF::reciprocal(value);
        EXPECT_NEAR(recip.getMagnitude(), 0.5f, 1e-5f);
        EXPECT_NEAR(recip.getPhase(), -PI_F / 4, 1e-5f);

        // Rotation
        auto rotated = OpsF::rotate(value, PI_F / 2);
        EXPECT_NEAR(rotated.getMagnitude(), 2.0f, 1e-5f);
        EXPECT_NEAR(rotated.getPhase(), 3 * PI_F / 4, 1e-5f);
    }

    // ========== Edge Case Tests ==========
    TEST_F(PolarOperationsTest, LargeMagnitudeOperations) {
        // Test operations with large but valid magnitudes
        double largeMag = MAX_MAG * 0.1;  // 10% of max
        PolarDouble large1(largeMag, PI / 4);
        PolarDouble large2(largeMag, -PI / 4);

        // Addition shouldn't overflow
        auto sum = PolarOperations<double>::add(large1, large2);
        EXPECT_FALSE(std::isinf(sum.getMagnitude()));
        EXPECT_FALSE(std::isnan(sum.getMagnitude()));

        // Division should work
        PolarDouble divisor(2.0, 0.0);
        auto quot = PolarOperations<double>::divide(large1, divisor);
        EXPECT_NEAR(quot.getMagnitude(), largeMag / 2.0, largeMag * EPSILON);
    }

    TEST_F(PolarOperationsTest, SmallMagnitudeOperations) {
        // Test operations with small magnitudes
        // Use sqrt of a reasonable small value so multiplication doesn't underflow
        double smallMag = std::sqrt(MIN_MAG * 1e6);  // Small but won't underflow when squared
        PolarDouble small1(smallMag, PI / 4);
        PolarDouble small2(smallMag, -PI / 4);

        // Multiplication should preserve precision (product is still above MIN_MAG)
        auto prod = PolarOperations<double>::multiply(small1, small2);
        EXPECT_FALSE(prod.isZero());  // Should not underflow to zero
        EXPECT_FALSE(std::isnan(prod.getMagnitude()));

        // Addition of small values
        auto sum = PolarOperations<double>::add(small1, small2);
        EXPECT_FALSE(std::isnan(sum.getMagnitude()));

        // Test that truly tiny values do get treated as zero appropriately
        double tinyMag = MIN_MAG / 2;
        PolarDouble tiny1(tinyMag, 0.0);
        EXPECT_TRUE(tiny1.isZero()) << "Values below MIN_MAG should be treated as zero";
    }

    TEST_F(PolarOperationsTest, PhaseBoundaryTransitions) {
        // Test operations that cross phase boundaries
        PolarDouble nearPi(1.0, PI - 0.1);
        PolarDouble nearNegPi(1.0, -PI + 0.1);

        // Rotation across +π boundary
        auto rotated = PolarOperations<double>::rotate(nearPi, 0.2);
        EXPECT_TRUE(rotated.getPhase() < 0)
            << "Rotation past +π should wrap to negative phase";

        // Rotation across -π boundary
        rotated = PolarOperations<double>::rotate(nearNegPi, -0.2);
        EXPECT_TRUE(rotated.getPhase() > 0)
            << "Rotation past -π should wrap to positive phase";

        // Multiply conjugate near boundaries
        auto result = PolarOperations<double>::multiplyConjugate(nearPi, nearNegPi);
        EXPECT_FALSE(std::isnan(result.getPhase()));
    }

    TEST_F(PolarOperationsTest, AdditionSamePhase) {
        // Adding vectors with the same phase should double the magnitude
        PolarDouble a(1.0, PI / 4);
        PolarDouble b(1.0, PI / 4);

        auto sum = PolarOperations<double>::add(a, b);
        EXPECT_NEAR(sum.getMagnitude(), 2.0, EPSILON * 10);
        EXPECT_NEAR(sum.getPhase(), PI / 4, EPSILON * 10);

        // Adding vectors with the same phase but different magnitudes
        PolarDouble c(3.0, PI / 3);
        PolarDouble d(2.0, PI / 3);

        sum = PolarOperations<double>::add(c, d);
        EXPECT_NEAR(sum.getMagnitude(), 5.0, EPSILON * 10);
        EXPECT_NEAR(sum.getPhase(), PI / 3, EPSILON * 10);
    }

    TEST_F(PolarOperationsTest, IsEffectivelyZeroRect) {
        // Test the rectangular zero detection
        RectangularForm<double> zero{0.0, 0.0};
        EXPECT_TRUE(PolarOperations<double>::isEffectivelyZeroRect(zero));

        RectangularForm<double> nearZero{MIN_MAG / 2, MIN_MAG / 2};
        EXPECT_TRUE(PolarOperations<double>::isEffectivelyZeroRect(nearZero));

        RectangularForm<double> notZero{1.0, 0.0};
        EXPECT_FALSE(PolarOperations<double>::isEffectivelyZeroRect(notZero));

        RectangularForm<double> notZero2{0.0, 1.0};
        EXPECT_FALSE(PolarOperations<double>::isEffectivelyZeroRect(notZero2));

        // Test with custom threshold
        RectangularForm<double> customThreshold{0.01, 0.01};
        EXPECT_FALSE(PolarOperations<double>::isEffectivelyZeroRect(customThreshold));
        EXPECT_TRUE(PolarOperations<double>::isEffectivelyZeroRect(customThreshold, 0.1));
    }

    TEST_F(PolarOperationsTest, DetermineZeroThreshold) {
        PolarDouble small(0.001, 0.0);
        PolarDouble large(1000.0, 0.0);

        // Threshold should scale with larger magnitude
        auto threshold = PolarOperations<double>::determineZeroThreshold(small, large);
        EXPECT_GT(threshold, 0.0);
        EXPECT_NEAR(threshold, 1000.0 * EPSILON * 100, 1e-10);
    }

} // namespace dsp::polar::test