#include <new>
#include <string>

#include <binder/IBinder.h>
#include <nativebase/nativebase.h>
#define private public
#include <ui/Fence.h>
#undef private
#include <ui/GraphicBufferMapper.h>
#include <ui/Rect.h>

extern "C" {
    void _ZN7android5FenceC1Ev(void* thisptr) {
        new (thisptr) android::Fence();
    }

    void _ZN7android5FenceD1Ev(void* thisptr) {
        static_cast<android::Fence*>(thisptr)->~Fence();
    }

    void _ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPv(
        void* thisptr, buffer_handle_t, uint32_t, const android::Rect&, void**);

    void _ZN7android19GraphicBufferMapper4lockEPK13native_handleiRKNS_4RectEPPv(
        void* thisptr, buffer_handle_t handle, int usage, const android::Rect& bounds, void** vaddr) {
        _ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPv(
            thisptr, handle, static_cast<uint32_t>(usage), bounds, vaddr);
    }

    void _ZN7android11IDumpTunnel11asInterfaceERKNS_2spINS_7IBinderEEE(const android::sp<android::IBinder>&) {}

    void _ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
        void* thisptr, uint32_t, uint32_t, int32_t, uint32_t, std::string);

    void _ZN7android13GraphicBufferC1Ejjij(
        void* thisptr, uint32_t inWidth, uint32_t inHeight, int32_t inFormat, uint32_t inUsage) {
        _ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE(
            thisptr, inWidth, inHeight, inFormat, inUsage, "<Unknown>");
    }

    void _ZN7android13GraphicBufferC1EjjijjjP13native_handleb(
        void* thisptr, uint32_t, uint32_t, int32_t, uint32_t, uint32_t, uint32_t, native_handle_t*, bool);

    void _ZN7android13GraphicBufferC1EjjijjP13native_handleb(
        void* thisptr, uint32_t inWidth, uint32_t inHeight, int32_t inFormat, uint32_t inUsage,
        uint32_t inStride, native_handle_t* inHandle, bool keepOwnership) {
        _ZN7android13GraphicBufferC1EjjijjjP13native_handleb(
            thisptr, inWidth, inHeight, inFormat, 1, inUsage, inStride, inHandle, keepOwnership);
    }

    void _ZN7android13GraphicBuffer4fromEP19ANativeWindowBuffer(ANativeWindowBuffer*);

    void _ZN7android13GraphicBufferC1EP19ANativeWindowBufferb(ANativeWindowBuffer* buffer, bool) {
        _ZN7android13GraphicBuffer4fromEP19ANativeWindowBuffer(buffer);
    }

    int ifc_ipv6_trigger_rs(const char* ifname __unused) {
        return 0;
    }

    int ifc_ccmni_md_cfg(const char* ifname __unused, int md_id __unused) {
        return 0;
    }

    void MtkMali_DumpCallStack() {}

    int ifc_set_txq_state(const char* ifname __unused, int state __unused) {
        return 0;
    }
}
