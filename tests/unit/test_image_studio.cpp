#include "test_framework.h"

#include "inference/image_studio/image_studio.h"

#include <chrono>
#include <filesystem>
#include <fstream>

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

HCS_TEST(image_studio_autofit_has_aligned_size_under_a_custom_cap)
{
    const auto fit = hcs::image::autoFitDimensions(1920, 1080, 1001, 16);
    CHECK_EQ(fit.fit_width, 992u);
    CHECK_EQ(fit.fit_height % 16u, 0u);
    const auto impossible = hcs::image::autoFitDimensions(10, 10, 8, 16);
    CHECK_EQ(impossible.fit_width, 0u);
    CHECK_EQ(impossible.fit_height, 0u);
    const auto large = hcs::image::autoFitDimensions(UINT32_MAX, UINT32_MAX, UINT32_MAX, 16);
    CHECK_EQ(large.fit_width, UINT32_MAX - 15);
}

HCS_TEST(image_studio_upscale_can_reuse_the_source_object)
{
    hcs::image::ImageBuffer image{1, 1, {12, 34, 56}};
    HCS_REQUIRE_OK(hcs::image::upscale2xAndGrade(image, {}, &image));
    CHECK_EQ(image.width, 2u);
    CHECK_EQ(image.height, 2u);
    CHECK_EQ(image.rgb, (std::vector<uint8_t>{12, 34, 56, 12, 34, 56, 12, 34, 56, 12, 34, 56}));
}

HCS_TEST(image_studio_bmp_writes_full_width_fields)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path() /
                      ("hcsuda-wide-" + std::to_string(stamp) + ".bmp");
    hcs::image::ImageBuffer image{65536, 1, std::vector<uint8_t>(65536 * 3, 0)};
    HCS_REQUIRE_OK(hcs::image::writeBmp(path, image));
    unsigned char header[54]{};
    {
        std::ifstream file(path, std::ios::binary);
        file.read(reinterpret_cast<char*>(header), sizeof(header));
    }
    std::filesystem::remove(path);
    CHECK_EQ(header[20], 1u);
}
