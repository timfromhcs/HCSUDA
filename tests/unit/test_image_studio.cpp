#include "test_framework.h"

#include "inference/image_studio/image_studio.h"
#include "inference/runtime/inference_runtime.h"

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

HCS_TEST(flux_components_manifest_auto_resolves_encoder_and_vae)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = std::filesystem::temp_directory_path() /
                     ("hcsuda-flux-comp-" + std::to_string(stamp));
    std::filesystem::create_directories(dir / "sub");
    const auto model = dir / "flux-test.gguf";
    const auto comp = dir / "flux-test.components.json";
    const auto llm = dir / "sub" / "qwen.gguf";
    const auto vae = dir / "sub" / "vae.safetensors";
    { std::ofstream(model) << "gguf"; }
    { std::ofstream(llm) << "llm"; }
    { std::ofstream(vae) << "vae"; }
    { std::ofstream(comp) << "{\"llm\":\"sub/qwen.gguf\",\"vae\":\"sub/vae.safetensors\"}"; }

    hcs::inference::ImageRequest req;
    req.diffusion_model = model;
    CHECK(hcs::inference::applyDiffusionComponents(req));
    CHECK_EQ(req.llm_encoder.filename().string(), std::string("qwen.gguf"));
    CHECK_EQ(req.vae.filename().string(), std::string("vae.safetensors"));

    std::filesystem::remove_all(dir);
}

HCS_TEST(wan_video_request_validation_and_command_builder)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = std::filesystem::temp_directory_path() /
                     ("hcsuda-wan-" + std::to_string(stamp));
    std::filesystem::create_directories(dir);
    const auto model = dir / "wan2.2.gguf";
    { std::ofstream(model) << "gguf"; }

    hcs::inference::VideoRequest req;
    req.diffusion_model = model;
    req.prompt = "Ocean waves";
    req.frames = 200;
    std::string err;
    CHECK(!hcs::inference::validateVideoRequest(req, err));

    req.frames = 17;
    req.vae_format = "wan";
    CHECK(hcs::inference::validateVideoRequest(req, err));

    hcs::inference::RuntimeBackends b;
    b.sd_cli = "C:\\tools\\sd-cli.exe";
    b.has_sd = true;
    const auto cmd = hcs::inference::buildVideoCommand(b, req);
    CHECK(cmd.find("--vae-format") != std::string::npos);
    CHECK(cmd.find("--video-frames") != std::string::npos);

    std::filesystem::remove_all(dir);
}

HCS_TEST(gguf_lora_merge_updates_f32_tensors_atomically)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = std::filesystem::temp_directory_path() /
                     ("hcsuda-merge-" + std::to_string(stamp));
    std::filesystem::create_directories(dir);

    auto writeTinyGguf = [](const std::filesystem::path& p, float v0, float v1) {
        std::ofstream f(p, std::ios::binary);
        auto writeU32 = [&](uint32_t v) { f.write(reinterpret_cast<const char*>(&v), 4); };
        auto writeU64 = [&](uint64_t v) { f.write(reinterpret_cast<const char*>(&v), 8); };
        f.write("GGUF", 4);
        writeU32(3); // version 3
        writeU64(1); // tensor_count
        writeU64(0); // kv_count
        const std::string name = "w.weight";
        writeU64(name.size());
        f.write(name.data(), static_cast<std::streamsize>(name.size()));
        writeU32(1); // n_dims
        writeU64(2); // dim0 = 2
        writeU32(0); // ggml_type = F32
        writeU64(0); // offset = 0
        // pad to 32-byte alignment
        while ((static_cast<uint64_t>(f.tellp()) % 32) != 0) {
            char z = 0;
            f.write(&z, 1);
        }
        f.write(reinterpret_cast<const char*>(&v0), 4);
        f.write(reinterpret_cast<const char*>(&v1), 4);
    };

    const auto base = dir / "base.gguf";
    const auto delta = dir / "delta.gguf";
    const auto out = dir / "merged.gguf";
    writeTinyGguf(base, 1.0f, 2.0f);
    writeTinyGguf(delta, 4.0f, -2.0f);

    hcs::inference::LoraMergeRequest req;
    req.base_gguf = base;
    req.delta_gguf = delta;
    req.output_gguf = out;
    req.scale = 0.5f;
    const auto res = hcs::inference::mergeGgufLora(req);
    CHECK(res.ok);
    CHECK_EQ(res.merged_tensors, 1ULL);
    CHECK(std::filesystem::is_regular_file(out));
    CHECK(res.l2_after > 3.0 && res.l2_after < 3.5);

    std::filesystem::remove_all(dir);
}

HCS_TEST(image_studio_1_to_1_dimensions_and_edit_transforms)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto bmpPath = std::filesystem::temp_directory_path() /
                         ("hcsuda-dim-" + std::to_string(stamp) + ".bmp");
    hcs::image::ImageBuffer src{40, 24, std::vector<uint8_t>(40u * 24u * 3u, 100)};
    src.rgb[0] = 200; src.rgb[1] = 100; src.rgb[2] = 50;
    HCS_REQUIRE_OK(hcs::image::writeBmp(bmpPath, src));

    uint32_t w = 0, h = 0;
    CHECK(hcs::image::readImageDimensions(bmpPath, &w, &h));
    CHECK_EQ(w, 40u);
    CHECK_EQ(h, 24u);
    std::filesystem::remove(bmpPath);

    hcs::image::ImageBuffer rot, flipped, gray, sharp, cropped, resized;
    HCS_REQUIRE_OK(hcs::image::rotateImage90(src, 1, &rot));
    CHECK_EQ(rot.width, 24u);
    CHECK_EQ(rot.height, 40u);
    HCS_REQUIRE_OK(hcs::image::flipImage(src, true, false, &flipped));
    CHECK_EQ(flipped.width, 40u);
    HCS_REQUIRE_OK(hcs::image::applyGrayscale(src, &gray));
    CHECK_EQ(gray.rgb[0], gray.rgb[1]);
    HCS_REQUIRE_OK(hcs::image::applySharpen(src, 0.5f, &sharp));
    HCS_REQUIRE_OK(hcs::image::cropImage(src, 4, 4, 16, 12, &cropped));
    CHECK_EQ(cropped.width, 16u);
    CHECK_EQ(cropped.height, 12u);
    HCS_REQUIRE_OK(hcs::image::resizeImage(src, 80, 48, &resized));
    CHECK_EQ(resized.width, 80u);
    CHECK_EQ(resized.height, 48u);
}

HCS_TEST(qlora_4bit_training_and_vlm_validation)
{
    hcs::inference::QloraTrainRequest qreq;
    qreq.steps = 5;
    qreq.rank = 4;
    qreq.bits = 4;
    const auto qres = hcs::inference::runQloraTrain(qreq);
    CHECK(qres.ok);
    CHECK(qres.quantized_bytes > 0);
    CHECK(qres.json.find("\"qlora_4bit\"") != std::string::npos);

    hcs::inference::VlmRequest vreq;
    std::string err;
    CHECK(!hcs::inference::validateVlmRequest(vreq, err));
}
