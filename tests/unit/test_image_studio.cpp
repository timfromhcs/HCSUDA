#include "test_framework.h"

#include "inference/image_studio/image_studio.h"

#include <chrono>
#include <filesystem>

HCS_TEST(image_studio_autofit_aligns_any_input_size)
{
    const auto f1 = hcs::image::autoFitDimensions(1920, 1080, 1024, 16);
    CHECK_EQ(f1.fit_width, 1024u);
    CHECK_EQ(f1.fit_height % 16u, 0u);
    CHECK(f1.fit_height >= 560u && f1.fit_height <= 592u);

    const auto f2 = hcs::image::autoFitDimensions(333, 501, 1024, 16);
    CHECK_EQ(f2.fit_width % 16u, 0u);
    CHECK_EQ(f2.fit_height % 16u, 0u);
}

HCS_TEST(image_studio_upscale_2x_and_proof_bmp_work)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto b_path = std::filesystem::temp_directory_path() /
                        ("hcsuda-before-" + std::to_string(stamp) + ".bmp");
    const auto a_path = std::filesystem::temp_directory_path() /
                        ("hcsuda-after-" + std::to_string(stamp) + ".bmp");

    HCS_REQUIRE_OK(hcs::image::generateStudioProofBmp(b_path, a_path));
    CHECK(std::filesystem::exists(b_path));
    CHECK(std::filesystem::exists(a_path));
    CHECK(std::filesystem::file_size(a_path) > std::filesystem::file_size(b_path) * 3);

    std::filesystem::remove(b_path);
    std::filesystem::remove(a_path);
}
