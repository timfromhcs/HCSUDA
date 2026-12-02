#include "test_framework.h"
#include "core/internal.h"
#include "test_helpers.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {

struct VecAddCase {
    hcsContext context = nullptr;
    hcsBuffer a = nullptr, b = nullptr, c = nullptr;
    std::vector<float> hostA, hostB, hostC;
    uint32_t n = 1024;

    bool create(const char* label)
    {
        hostA.resize(n);
        hostB.resize(n);
        hostC.resize(n, 0.0f);
        testutil::fillPattern(hostA, 1.0f, 31);
        testutil::fillPattern(hostB, 1.0f, 32);
        if (testutil::makeBuffer(context, n * sizeof(float), hostA.data(), &a) != HCS_SUCCESS ||
            testutil::makeBuffer(context, n * sizeof(float), hostB.data(), &b) != HCS_SUCCESS ||
            testutil::makeBuffer(context, n * sizeof(float), nullptr, &c) != HCS_SUCCESS) {
            hcstest::reportFailure(__FILE__, __LINE__, label, "buffer creation failed");
            return false;
        }
        return true;
    }

    hcsDispatchDesc desc(float alpha) const
    {
        testutil::PushConsts push{};
        push.u0 = n;
        push.f0 = alpha;
        return testutil::makeDispatch({a, b, c}, n / 64, &push, sizeof(push));
    }

    bool verify(float alpha, const char* label)
    {
        if (hcsBufferDownload(c, 0, hostC.data(), n * sizeof(float)) != HCS_SUCCESS) {
            hcstest::reportFailure(__FILE__, __LINE__, label, "download failed");
            return false;
        }
        for (uint32_t i = 0; i < n; ++i) {
            const double expected = static_cast<double>(hostA[i]) +
                                    static_cast<double>(alpha) * static_cast<double>(hostB[i]);
            if (std::fabs(static_cast<double>(hostC[i]) - expected) > 2e-5) {
                char text[160];
                std::snprintf(text, sizeof(text), "%s: i=%u got=%.9g want=%.9g", label, i,
                              hostC[i], expected);
                hcstest::reportFailure(__FILE__, __LINE__, label, text);
                return false;
            }
        }
        return true;
    }

    void destroy()
    {
        if (a) hcsBufferDestroy(a);
        if (b) hcsBufferDestroy(b);
        if (c) hcsBufferDestroy(c);
    }
};

} // namespace

HCS_TEST(flow_async_dispatches_and_event_wait)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    VecAddCase data;
    data.context = session.context;
    if (!data.create("flow_async_dispatches_and_event_wait")) {
        return;
    }

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    hcsFlow flow = nullptr;
    HCS_REQUIRE_OK(hcsFlowCreate(session.context, nullptr, &flow));
    hcsEvent event = nullptr;
    HCS_REQUIRE_OK(hcsEventCreate(session.context, &event));

    const float lastAlpha = 1.0f + 7.0f;
    for (uint32_t i = 0; i < 8; ++i) {
        const auto desc = data.desc(1.0f + static_cast<float>(i));
        HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, flow));
    }
    HCS_REQUIRE_OK(hcsEventRecord(event, flow));
    /* The event observes fence status directly; no explicit synchronize is needed. */
    HCS_REQUIRE_OK(hcsEventWait(event, 10ull * 1000ull * 1000ull * 1000ull));
    HCS_REQUIRE_OK(hcsFlowSynchronize(flow, 10ull * 1000ull * 1000ull * 1000ull));
    CHECK(data.verify(lastAlpha, "flow_async_dispatches_and_event_wait"));
    const uint64_t firstBatchTarget = event->target;
    const auto next = data.desc(9.0f);
    HCS_REQUIRE_OK(hcsDispatch(kernel, &next, flow));
    HCS_REQUIRE_OK(hcsEventRecord(event, flow));
    const uint64_t nextTarget = event->target;
    HCS_REQUIRE_OK(hcsEventWait(event, 10ull * 1000ull * 1000ull * 1000ull));
    HCS_REQUIRE_OK(hcsFlowSynchronize(flow, UINT64_MAX));
    CHECK(data.verify(9.0f, "flow_async_dispatches_and_event_wait"));
    hcsEventDestroy(event);
    hcsFlowDestroy(flow);
    hcsKernelDestroy(kernel);
    data.destroy();
    CHECK_EQ(nextTarget, firstBatchTarget + 1);
}

HCS_TEST(flow_two_flows_are_independent)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    hcsFlow left = nullptr, right = nullptr;
    HCS_REQUIRE_OK(hcsFlowCreate(session.context, nullptr, &left));
    HCS_REQUIRE_OK(hcsFlowCreate(session.context, nullptr, &right));

    VecAddCase dataL, dataR;
    dataL.context = session.context;
    dataR.context = session.context;
    CHECK(dataL.create("flow_two_flows_left"));
    CHECK(dataR.create("flow_two_flows_right"));

    const float alphaL = 2.5f;
    const float alphaR = -0.75f;
    const auto descL = dataL.desc(alphaL);
    const auto descR = dataR.desc(alphaR);
    HCS_REQUIRE_OK(hcsDispatch(kernel, &descL, left));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &descR, right));
    /* Synchronize in the opposite order from submission. */
    HCS_REQUIRE_OK(hcsFlowSynchronize(right, UINT64_MAX));
    HCS_REQUIRE_OK(hcsFlowSynchronize(left, UINT64_MAX));
    CHECK(dataL.verify(alphaL, "flow_two_flows_left"));
    CHECK(dataR.verify(alphaR, "flow_two_flows_right"));

    hcsFlowDestroy(left);
    hcsFlowDestroy(right);
    hcsKernelDestroy(kernel);
    dataL.destroy();
    dataR.destroy();
}

HCS_TEST(flow_event_timeout_and_validation)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    hcsFlow flow = nullptr;
    HCS_REQUIRE_OK(hcsFlowCreate(session.context, nullptr, &flow));
    hcsEvent event = nullptr;
    HCS_REQUIRE_OK(hcsEventCreate(session.context, &event));

    CHECK_EQ(hcsEventWait(event, 0), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsEventRecord(event, nullptr), HCS_E_INVALID_ARGUMENT);
    /* A marker on an idle flow is already satisfied. */
    HCS_REQUIRE_OK(hcsEventRecord(event, flow));
    HCS_REQUIRE_OK(hcsEventWait(event, 0));
    CHECK_EQ(hcsFlowSynchronize(nullptr, 0), HCS_E_INVALID_ARGUMENT);

    hcsEventDestroy(event);
    hcsFlowDestroy(flow);
}

HCS_TEST(flow_unrecorded_event_and_empty_flow)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_CPU)) {
        hcstest::reportSkip("no CPU device available");
        return;
    }
    hcsFlow flow = nullptr;
    HCS_REQUIRE_OK(hcsFlowCreate(session.context, nullptr, &flow));
    hcsEvent event = nullptr;
    HCS_REQUIRE_OK(hcsEventCreate(session.context, &event));

    /* A freshly created event has no flow/target; waiting on it must fail closed. */
    CHECK_EQ(hcsEventWait(event, 0), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsEventWait(event, 1'000'000), HCS_E_INVALID_ARGUMENT);
    /* An empty flow has no submissions and completes immediately. */
    HCS_REQUIRE_OK(hcsFlowSynchronize(flow, 0));

    hcsEventDestroy(event);
    hcsFlowDestroy(flow);
}

HCS_TEST(flow_cpu_backend_completes_immediately)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_CPU)) {
        hcstest::reportSkip("no CPU device available");
        return;
    }
    VecAddCase data;
    data.context = session.context;
    CHECK(data.create("flow_cpu_backend_completes_immediately"));

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    hcsFlow flow = nullptr;
    HCS_REQUIRE_OK(hcsFlowCreate(session.context, nullptr, &flow));
    hcsEvent event = nullptr;
    HCS_REQUIRE_OK(hcsEventCreate(session.context, &event));

    const float alpha = 3.25f;
    const auto desc = data.desc(alpha);
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, flow));
    HCS_REQUIRE_OK(hcsEventRecord(event, flow));
    HCS_REQUIRE_OK(hcsEventWait(event, 0)); /* CPU dispatch is synchronous */
    HCS_REQUIRE_OK(hcsFlowSynchronize(flow, 0));
    const hcsResult waitAfterSync = hcsEventWait(event, 0);
    CHECK(data.verify(alpha, "flow_cpu_backend_completes_immediately"));

    hcsEventDestroy(event);
    hcsFlowDestroy(flow);
    hcsKernelDestroy(kernel);
    data.destroy();
    CHECK_EQ(waitAfterSync, HCS_SUCCESS);
}

namespace {

class NeverCompletesFlow final : public hcs::BackendFlow {
public:
    hcsResult synchronize(uint64_t) override { return HCS_E_TIMEOUT; }
    uint64_t completed() const override { return 0; }
};

} // namespace

HCS_TEST(flow_event_wait_timeout_path)
{
    /* Unit-level timeout proof without depending on GPU scheduling: a backend flow whose
     * completion counter never advances must produce HCS_E_TIMEOUT. */
    hcs_context_t context;
    hcs_flow_t flow;
    flow.context = &context;
    flow.impl = std::make_unique<NeverCompletesFlow>();
    hcs_event_t event;
    event.context = &context;
    event.flow = &flow;
    event.target = 1;
    event.recorded = true;
    CHECK_EQ(hcsEventWait(&event, 1'000'000), HCS_E_TIMEOUT);
}

namespace {

class DeviceLossFlow final : public hcs::BackendFlow {
public:
    explicit DeviceLossFlow(bool failOnSync) : failOnSync_(failOnSync) {}

    hcsResult synchronize(uint64_t) override
    {
        if (failOnSync_) {
            lost_ = true;
            return HCS_E_DEVICE_LOST;
        }
        return HCS_SUCCESS;
    }

    uint64_t completed() const override { return 0; }
    bool isDeviceLost() const override { return lost_ || failOnSync_; }

private:
    bool failOnSync_ = false;
    bool lost_ = false;
};

class DeviceLossContext final : public hcs::BackendContext {
public:
    explicit DeviceLossContext(bool failOnDispatch, bool failFlowSync)
        : failOnDispatch_(failOnDispatch), failFlowSync_(failFlowSync)
    {
    }

    hcsResult createBuffer(hcs_buffer_t* buffer) override
    {
        backing_.emplace_back(static_cast<size_t>(buffer->size), uint8_t{0});
        buffer->host = backing_.back().data();
        return HCS_SUCCESS;
    }
    void destroyBuffer(hcs_buffer_t* buffer) override { buffer->host = nullptr; }

    hcsResult dispatch(hcs_kernel_t*, const hcsDispatchDesc*, hcsFlow) override
    {
        ++dispatchCalls_;
        return failOnDispatch_ ? HCS_E_DEVICE_LOST : HCS_SUCCESS;
    }

    std::unique_ptr<hcs::BackendFlow> createFlow(hcs_flow_t*) override
    {
        return std::make_unique<DeviceLossFlow>(failFlowSync_);
    }
    void destroyFlow(hcs_flow_t*) override {}

    hcsResult createProgram(hcs_program_t*, const void*, size_t) override
    {
        return HCS_SUCCESS;
    }
    hcsResult createProgramKernel(hcs_program_t*, hcs_kernel_t*) override
    {
        return HCS_SUCCESS;
    }
    hcsResult synchronize() override { return HCS_SUCCESS; }
    const char* name() const override { return "MockDeviceLoss"; }

    int dispatchCalls() const { return dispatchCalls_; }

private:
    bool failOnDispatch_ = false;
    bool failFlowSync_ = false;
    int dispatchCalls_ = 0;
    std::vector<std::vector<uint8_t>> backing_;
};

} // namespace

HCS_TEST(device_loss_invalidates_context_and_rejects_stale_handles)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    hcsDevice cpuDev = nullptr;
    HCS_REQUIRE_OK(testutil::findDevice(HCS_BACKEND_CPU, &cpuDev));

    /* Case A: dispatch triggers HCS_E_DEVICE_LOST; context must invalidate all child handles. */
    auto ctxA = std::make_unique<hcs_context_t>();
    ctxA->device = cpuDev;
    auto* rawMockA = new DeviceLossContext(true, false);
    ctxA->impl.reset(rawMockA);
    hcsContext lostCtx = ctxA.release();

    hcsBufferDesc bdesc{};
    bdesc.struct_size = sizeof(bdesc);
    bdesc.size = 64;
    hcsBuffer buf = nullptr;
    HCS_REQUIRE_OK(hcsBufferCreate(lostCtx, &bdesc, &buf));
    hcsFlow flow = nullptr;
    HCS_REQUIRE_OK(hcsFlowCreate(lostCtx, nullptr, &flow));
    hcsEvent ev = nullptr;
    HCS_REQUIRE_OK(hcsEventCreate(lostCtx, &ev));
    hcsKernel kern = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(lostCtx, "vecadd_f32", &kern));
    hcsGraph graph = nullptr;
    HCS_REQUIRE_OK(hcsGraphCreate(lostCtx, &graph));

    hcsDispatchDesc ddesc{};
    ddesc.struct_size = sizeof(ddesc);
    ddesc.buffer_count = 1;
    ddesc.buffers[0] = buf;
    ddesc.group_count_x = 1;
    ddesc.group_count_y = 1;
    ddesc.group_count_z = 1;

    CHECK_EQ(hcsDispatch(kern, &ddesc, flow), HCS_E_DEVICE_LOST);
    CHECK(lostCtx->device_lost.load());

    /* Every subsequent operation on the lost context and its child handles fails closed. */
    uint8_t scratch[64]{};
    hcsBuffer buf2 = nullptr;
    hcsFlow flow2 = nullptr;
    hcsEvent ev2 = nullptr;
    hcsKernel kern2 = nullptr;
    hcsGraph graph2 = nullptr;
    hcsProgram prog2 = nullptr;
    uint32_t validSpv[6] = {0x07230203u, 0x00010000u, 0u, 2u, 0u, 0x00010000u};
    CHECK_EQ(hcsBufferCreate(lostCtx, &bdesc, &buf2), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsBufferUpload(buf, 0, scratch, sizeof(scratch)), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsBufferDownload(buf, 0, scratch, sizeof(scratch)), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsBufferClear(buf, 0, sizeof(scratch)), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsFlowCreate(lostCtx, nullptr, &flow2), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsFlowSynchronize(flow, 0), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsEventCreate(lostCtx, &ev2), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsEventRecord(ev, flow), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsKernelCreate(lostCtx, "vecadd_f32", &kern2), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsDispatch(kern, &ddesc, nullptr), HCS_E_DEVICE_LOST);
    CHECK_EQ(rawMockA->dispatchCalls(), 1); /* second dispatch never reached backend */
    CHECK_EQ(hcsGraphCreate(lostCtx, &graph2), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsGraphCompile(graph), HCS_E_DEVICE_LOST);
    CHECK_EQ(hcsProgramCreateSpirv(lostCtx, validSpv, sizeof(validSpv), &prog2),
             HCS_E_DEVICE_LOST);

    /* Destruction of stale handles remains safe. */
    hcsGraphDestroy(graph);
    hcsKernelDestroy(kern);
    hcsEventDestroy(ev);
    hcsFlowDestroy(flow);
    hcsBufferDestroy(buf);
    hcsDestroyContext(lostCtx);

    /* Case B: flow sync and unbounded event wait propagate HCS_E_DEVICE_LOST without hanging. */
    auto ctxB = std::make_unique<hcs_context_t>();
    ctxB->device = cpuDev;
    ctxB->impl = std::make_unique<DeviceLossContext>(false, true);
    hcsContext lostCtxB = ctxB.release();

    hcsFlow flowB = nullptr;
    HCS_REQUIRE_OK(hcsFlowCreate(lostCtxB, nullptr, &flowB));
    hcsEvent evB = nullptr;
    HCS_REQUIRE_OK(hcsEventCreate(lostCtxB, &evB));
    hcsKernel kernB = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(lostCtxB, "vecadd_f32", &kernB));
    hcsDispatchDesc ddescB{};
    ddescB.struct_size = sizeof(ddescB);
    ddescB.group_count_x = 1;
    ddescB.group_count_y = 1;
    ddescB.group_count_z = 1;
    HCS_REQUIRE_OK(hcsDispatch(kernB, &ddescB, flowB));
    HCS_REQUIRE_OK(hcsEventRecord(evB, flowB));
    CHECK_EQ(hcsEventWait(evB, UINT64_MAX), HCS_E_DEVICE_LOST);
    CHECK(lostCtxB->device_lost.load());
    CHECK_EQ(hcsFlowSynchronize(flowB, 0), HCS_E_DEVICE_LOST);

    hcsKernelDestroy(kernB);
    hcsEventDestroy(evB);
    hcsFlowDestroy(flowB);
    hcsDestroyContext(lostCtxB);
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(device_loss_allows_clean_recreation_and_reinit)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    hcsDevice cpuDev = nullptr;
    HCS_REQUIRE_OK(testutil::findDevice(HCS_BACKEND_CPU, &cpuDev));

    auto lost = std::make_unique<hcs_context_t>();
    lost->device = cpuDev;
    lost->impl = std::make_unique<DeviceLossContext>(true, false);
    hcsContext lostCtx = lost.release();
    hcsKernel lostK = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(lostCtx, "vecadd_f32", &lostK));
    hcsDispatchDesc d{};
    d.struct_size = sizeof(d);
    d.group_count_x = 1;
    d.group_count_y = 1;
    d.group_count_z = 1;
    CHECK_EQ(hcsDispatch(lostK, &d, nullptr), HCS_E_DEVICE_LOST);
    hcsKernelDestroy(lostK);
    hcsDestroyContext(lostCtx);

    /* Re-init and verify a fresh real context (Vulkan if present, else CPU) computes normally. */
    HCS_REQUIRE_OK(hcsShutdown());
    {
        testutil::DeviceSession fresh;
        if (!fresh.open(HCS_BACKEND_VULKAN)) {
            fresh.close();
            CHECK(fresh.open(HCS_BACKEND_CPU));
        }
        VecAddCase data;
        data.context = fresh.context;
        CHECK(data.create("device_loss_recovery"));
        hcsKernel k = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(fresh.context, "vecadd_f32", &k));
        const auto desc = data.desc(2.0f);
        HCS_REQUIRE_OK(hcsDispatch(k, &desc, nullptr));
        CHECK(data.verify(2.0f, "device_loss_recovery"));
        hcsKernelDestroy(k);
        data.destroy();
    }
}
