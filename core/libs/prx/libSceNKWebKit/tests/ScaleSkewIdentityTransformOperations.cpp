#include "prx/libc/include/General.hpp"
#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/libSceNKWebKit.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

#include "../src/WtfTextAbi.hpp"

namespace {

using NKWebKit::WtfAbi::String;
using NKWebKit::WtfAbi::StringBuilder;
using NKWebKit::WtfAbi::TextStream;
using OpType = WebCore::TransformOperation::Type;
using WebCore::IdentityTransformOperation;
using WebCore::ScaleTransformOperation;
using WebCore::SkewTransformOperation;
using WebCore::TransformationMatrix;
using WebCore::TransformOperation;

void Check(bool condition, int line) {
    if (!condition) {
        std::fprintf(stderr, "Scale/Skew/Identity TransformOperation check failed at line %d\n", line);
        std::abort();
    }
}
#define Require(value) Check((value), __LINE__)

template<typename Function> bool ThrowsInvalid(Function function) {
    try {
        function();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

template<typename Function> bool ThrowsNotImplemented(Function function) {
    const auto before = NotImplementedCalls_nid_no_patch();
    try {
        function();
    } catch (const std::invalid_argument&) {
        return false;
    } catch (const std::runtime_error&) {
        return NotImplementedCalls_nid_no_patch() > before;
    }
    return false;
}

const double Pi = std::acos(-1.0);

bool Near(double value, double expected) {
    return std::fabs(value - expected) < 1e-12;
}

TextStream NewStream() {
    StringBuilder builder{String()};
    builder.shouldCrashOnOverflow = true;
    builder.is8Bit = true;
    TextStream stream{builder};
    stream.formattingFlags = 0;
    stream.multiLineMode = false;
    stream.indent = 0;
    return stream;
}

std::string Release(TextStream& stream) {
    String released = _ZN3WTF10TextStream7releaseEv(&stream);
    std::string result;
    if (!released.impl) return result;
    Require(released.impl->hashAndFlags & 4);
    for (unsigned i = 0; i < released.impl->length; ++i)
        result.push_back(static_cast<char>(static_cast<const unsigned char*>(released.impl->data)[i]));
    return result;
}

template<typename Self, typename Dump>
std::string DumpToString(const Self* self, Dump dump) {
    TextStream stream = NewStream();
    dump(self, stream);
    Require(stream.formattingFlags == 0);
    return Release(stream);
}

template<typename Function>
Function Slot(const TransformOperation* operation, int slot) {
    return reinterpret_cast<Function>(const_cast<void*>(static_cast<const void* const*>(operation->m_vptr)[slot]));
}

using VirtualBool = bool (APS5_VABI*)(const TransformOperation*);
using VirtualType = OpType (APS5_VABI*)(const TransformOperation*);
using VirtualRef = WebCore::TransformOperationRef (APS5_VABI*)(TransformOperation*, const WebCore::FloatSize&);
using VirtualDestroy = void (APS5_VABI*)(TransformOperation*);

bool VirtualIsIdentity(const TransformOperation* operation) {
    return Slot<VirtualBool>(operation, 5)(operation);
}

OpType VirtualPrimitiveType(const TransformOperation* operation) {
    return Slot<VirtualType>(operation, 8)(operation);
}

bool VirtualIsAffectedByTransformOrigin(const TransformOperation* operation) {
    return Slot<VirtualBool>(operation, 9)(operation);
}

bool VirtualIsRepresentableIn2D(const TransformOperation* operation) {
    return Slot<VirtualBool>(operation, 10)(operation);
}

void Destroy(TransformOperation* operation) {
    Slot<VirtualDestroy>(operation, 1)(operation);
}

SkewTransformOperation* AsSkew(WebCore::TransformOperationRef ref) {
    return static_cast<SkewTransformOperation*>(ref.m_ptr);
}

ScaleTransformOperation* AsScale(WebCore::TransformOperationRef ref) {
    return static_cast<ScaleTransformOperation*>(ref.m_ptr);
}

IdentityTransformOperation* AsIdentity(WebCore::TransformOperationRef ref) {
    return static_cast<IdentityTransformOperation*>(ref.m_ptr);
}

SkewTransformOperation* CreateSkew(double x, double y, OpType type) {
    return AsSkew(_ZN7WebCore22SkewTransformOperation6createEddNS_18TransformOperation13OperationTypeE(x, y, type));
}

ScaleTransformOperation* CreateScale(double x, double y, double z, OpType type) {
    return AsScale(_ZN7WebCore23ScaleTransformOperation6createEdddNS_18TransformOperation13OperationTypeE(x, y, z, type));
}

void TestScale3d() {
    TransformationMatrix matrix;
    double value = 1.0;
    for (auto& row : matrix.m_matrix) {
        for (double& cell : row) cell = value++;
    }
    TransformationMatrix& result = _ZN7WebCore20TransformationMatrix7scale3dEddd(&matrix, 2.0, 3.0, 4.0);
    Require(&result == &matrix);
    value = 1.0;
    const double factors[4] = {2.0, 3.0, 4.0, 1.0};
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) Require(matrix.m_matrix[row][column] == factors[row] * value++);
    }
    Require(ThrowsInvalid([] { _ZN7WebCore20TransformationMatrix7scale3dEddd(nullptr, 1.0, 1.0, 1.0); }));
}

void TestSkew() {
    auto* skew = CreateSkew(10.0, 20.0, OpType::Skew);
    Require(skew->m_refCount == 1 && skew->m_type == OpType::Skew);
    Require(_ZNK7WebCore22SkewTransformOperation6angleXEv(skew) == 10.0);
    Require(_ZNK7WebCore22SkewTransformOperation6angleYEv(skew) == 20.0);
    Require(!_ZNK7WebCore22SkewTransformOperation10isIdentityEv(skew));
    Require(_ZNK7WebCore22SkewTransformOperation27isAffectedByTransformOriginEv(skew));
    Require(!VirtualIsIdentity(skew));
    Require(VirtualIsAffectedByTransformOrigin(skew));
    Require(VirtualIsRepresentableIn2D(skew));
    Require(VirtualPrimitiveType(skew) == OpType::Skew);
    Require(DumpToString(skew, _ZNK7WebCore22SkewTransformOperation4dumpERN3WTF10TextStreamE) == "skew(10deg, 20deg)");

    auto* zero = CreateSkew(0.0, -0.0, OpType::SkewX);
    Require(_ZNK7WebCore22SkewTransformOperation10isIdentityEv(zero));
    Require(!_ZNK7WebCore22SkewTransformOperation27isAffectedByTransformOriginEv(zero));
    Require(VirtualPrimitiveType(zero) == OpType::SkewX);
    auto* fraction = CreateSkew(1.5, 0.0, OpType::SkewY);
    Require(DumpToString(fraction, _ZNK7WebCore22SkewTransformOperation4dumpERN3WTF10TextStreamE) == "skewY(1.50deg, 0deg)");

    auto* clone = AsSkew(_ZNK7WebCore22SkewTransformOperation5cloneEv(skew));
    Require(clone != skew && clone->m_refCount == 1);
    Require(_ZNK7WebCore22SkewTransformOperationeqERKNS_18TransformOperationE(skew, *clone));
    auto* otherType = CreateSkew(10.0, 20.0, OpType::SkewX);
    auto* otherValue = CreateSkew(10.0, 21.0, OpType::Skew);
    Require(!_ZNK7WebCore22SkewTransformOperationeqERKNS_18TransformOperationE(skew, *otherType));
    Require(!_ZNK7WebCore22SkewTransformOperationeqERKNS_18TransformOperationE(skew, *otherValue));

    TransformationMatrix matrix;
    const WebCore::FloatSize box{100.0f, 50.0f};
    Require(!_ZNK7WebCore22SkewTransformOperation5applyERNS_20TransformationMatrixERKNS_9FloatSizeE(skew, matrix, box));
    Require(Near(matrix.m_matrix[0][1], std::tan(20.0 * Pi / 180.0)));
    Require(Near(matrix.m_matrix[1][0], std::tan(10.0 * Pi / 180.0)));
    Require(matrix.m_matrix[0][0] == 1.0 && matrix.m_matrix[1][1] == 1.0 && matrix.m_matrix[2][2] == 1.0);

    auto* toIdentity = AsSkew(_ZN7WebCore22SkewTransformOperation5blendEPKNS_18TransformOperationEdb(skew, nullptr, 0.25, true));
    Require(toIdentity->m_angleX == 7.5 && toIdentity->m_angleY == 15.0 && toIdentity->m_type == OpType::Skew);
    auto* fromNull = AsSkew(_ZN7WebCore22SkewTransformOperation5blendEPKNS_18TransformOperationEdb(skew, nullptr, 0.25, false));
    Require(fromNull->m_angleX == 2.5 && fromNull->m_angleY == 5.0);
    auto* from = CreateSkew(20.0, 40.0, OpType::Skew);
    auto* blended = AsSkew(_ZN7WebCore22SkewTransformOperation5blendEPKNS_18TransformOperationEdb(skew, from, 0.5, false));
    Require(blended->m_angleX == 15.0 && blended->m_angleY == 30.0 && blended->m_type == OpType::Skew);
    auto* unchanged = _ZN7WebCore22SkewTransformOperation5blendEPKNS_18TransformOperationEdb(skew, otherType, 0.5, false).m_ptr;
    Require(unchanged == skew && skew->m_refCount == 2);
    skew->deref();

    auto* resolved = Slot<VirtualRef>(skew, 3)(skew, box).m_ptr;
    Require(resolved == skew && skew->m_refCount == 2);
    skew->deref();

    Require(ThrowsInvalid([] { CreateSkew(1.0, 2.0, OpType::Scale); }));
    Require(ThrowsInvalid([] { CreateSkew(1.0, 2.0, static_cast<OpType>(200)); }));
    Require(ThrowsInvalid([] { _ZN7WebCore22SkewTransformOperationC1EddNS_18TransformOperation13OperationTypeE(nullptr, 1.0, 2.0, OpType::Skew); }));
    Require(ThrowsInvalid([] { _ZNK7WebCore22SkewTransformOperation6angleXEv(nullptr); }));

    SkewTransformOperation stack{};
    _ZN7WebCore22SkewTransformOperationC2EddNS_18TransformOperation13OperationTypeE(&stack, 3.0, 4.0, OpType::SkewX);
    Require(stack.m_refCount == 1 && stack.m_type == OpType::SkewX && stack.m_angleX == 3.0 && stack.m_angleY == 4.0);
    _ZN7WebCore22SkewTransformOperationD2Ev(&stack);

    for (auto* operation : {zero, fraction, clone, otherType, otherValue, toIdentity, fromNull, from, blended})
        Destroy(operation);
    _ZN7WebCore22SkewTransformOperationD0Ev(skew);
}

void TestScale() {
    auto* scale = AsScale(_ZN7WebCore23ScaleTransformOperation6createEddNS_18TransformOperation13OperationTypeE(2.0, 3.0, OpType::Scale));
    Require(scale->m_refCount == 1 && scale->m_type == OpType::Scale);
    Require(_ZNK7WebCore23ScaleTransformOperation1xEv(scale) == 2.0);
    Require(_ZNK7WebCore23ScaleTransformOperation1yEv(scale) == 3.0);
    Require(_ZNK7WebCore23ScaleTransformOperation1zEv(scale) == 1.0);
    Require(_ZNK7WebCore23ScaleTransformOperation19isRepresentableIn2DEv(scale));
    Require(!_ZNK7WebCore23ScaleTransformOperation10isIdentityEv(scale));
    Require(_ZNK7WebCore23ScaleTransformOperation27isAffectedByTransformOriginEv(scale));
    Require(VirtualPrimitiveType(scale) == OpType::Scale);
    Require(VirtualIsRepresentableIn2D(scale));
    Require(DumpToString(scale, _ZNK7WebCore23ScaleTransformOperation4dumpERN3WTF10TextStreamE) == "scale(2, 3, 1)");

    auto* scale3d = CreateScale(2.0, 3.0, 4.0, OpType::Scale3D);
    Require(!_ZNK7WebCore23ScaleTransformOperation19isRepresentableIn2DEv(scale3d));
    Require(!VirtualIsRepresentableIn2D(scale3d));
    Require(VirtualPrimitiveType(scale3d) == OpType::Scale3D);
    auto* scaleZ = CreateScale(1.0, 1.0, 0.5, OpType::ScaleZ);
    Require(VirtualPrimitiveType(scaleZ) == OpType::Scale3D);
    Require(DumpToString(scaleZ, _ZNK7WebCore23ScaleTransformOperation4dumpERN3WTF10TextStreamE) == "scaleX(1, 1, 0.50)");
    auto* identity = CreateScale(1.0, 1.0, 1.0, OpType::ScaleX);
    Require(_ZNK7WebCore23ScaleTransformOperation10isIdentityEv(identity));
    Require(VirtualIsIdentity(identity));
    Require(!_ZNK7WebCore23ScaleTransformOperation27isAffectedByTransformOriginEv(identity));
    Require(!VirtualIsAffectedByTransformOrigin(identity));
    Require(VirtualPrimitiveType(identity) == OpType::Scale);

    TransformationMatrix matrix;
    const WebCore::FloatSize box{100.0f, 50.0f};
    Require(!_ZNK7WebCore23ScaleTransformOperation5applyERNS_20TransformationMatrixERKNS_9FloatSizeE(scale3d, matrix, box));
    Require(matrix.m_matrix[0][0] == 2.0 && matrix.m_matrix[1][1] == 3.0 && matrix.m_matrix[2][2] == 4.0 && matrix.m_matrix[3][3] == 1.0);
    Require(matrix.m_matrix[0][1] == 0.0 && matrix.m_matrix[2][0] == 0.0);

    auto* clone = AsScale(_ZNK7WebCore23ScaleTransformOperation5cloneEv(scale3d));
    Require(clone != scale3d && _ZNK7WebCore23ScaleTransformOperationeqERKNS_18TransformOperationE(scale3d, *clone));
    auto* otherZ = CreateScale(2.0, 3.0, 5.0, OpType::Scale3D);
    Require(!_ZNK7WebCore23ScaleTransformOperationeqERKNS_18TransformOperationE(scale3d, *otherZ));
    auto* otherType = CreateScale(2.0, 3.0, 4.0, OpType::ScaleZ);
    Require(!_ZNK7WebCore23ScaleTransformOperationeqERKNS_18TransformOperationE(scale3d, *otherType));

    auto* toIdentity = AsScale(_ZN7WebCore23ScaleTransformOperation5blendEPKNS_18TransformOperationEdb(scale3d, nullptr, 0.5, true));
    Require(toIdentity->m_x == 1.5 && toIdentity->m_y == 2.0 && toIdentity->m_z == 2.5 && toIdentity->m_type == OpType::Scale3D);
    auto* fromNull = AsScale(_ZN7WebCore23ScaleTransformOperation5blendEPKNS_18TransformOperationEdb(scale, nullptr, 0.5, false));
    Require(fromNull->m_x == 1.5 && fromNull->m_y == 2.0 && fromNull->m_z == 1.0 && fromNull->m_type == OpType::Scale);
    auto* mixed = AsScale(_ZN7WebCore23ScaleTransformOperation5blendEPKNS_18TransformOperationEdb(scale, scale3d, 0.5, false));
    Require(mixed->m_x == 2.0 && mixed->m_y == 3.0 && mixed->m_z == 2.5 && mixed->m_type == OpType::Scale3D);
    auto* scaleY = CreateScale(1.0, 4.0, 1.0, OpType::ScaleY);
    auto* shared2d = AsScale(_ZN7WebCore23ScaleTransformOperation5blendEPKNS_18TransformOperationEdb(identity, scaleY, 0.25, false));
    Require(shared2d->m_x == 1.0 && shared2d->m_y == 3.25 && shared2d->m_z == 1.0 && shared2d->m_type == OpType::Scale);
    auto* skew = CreateSkew(1.0, 2.0, OpType::Skew);
    auto* unchanged = _ZN7WebCore23ScaleTransformOperation5blendEPKNS_18TransformOperationEdb(scale, skew, 0.5, false).m_ptr;
    Require(unchanged == scale && scale->m_refCount == 2);
    scale->deref();

    Require(ThrowsInvalid([] { CreateScale(1.0, 1.0, 1.0, OpType::Translate); }));
    Require(ThrowsInvalid([] { _ZN7WebCore23ScaleTransformOperationC1EdddNS_18TransformOperation13OperationTypeE(nullptr, 1.0, 1.0, 1.0, OpType::Scale); }));
    Require(ThrowsInvalid([] { _ZNK7WebCore23ScaleTransformOperation1zEv(nullptr); }));

    for (TransformOperation* operation : std::initializer_list<TransformOperation*>{scale3d, scaleZ, identity, clone, otherZ, otherType, toIdentity, fromNull, mixed, scaleY, shared2d, skew})
        Destroy(operation);
    _ZN7WebCore23ScaleTransformOperationD0Ev(scale);
}

void TestIdentity() {
    auto* identity = AsIdentity(_ZN7WebCore26IdentityTransformOperation6createEv());
    Require(identity->m_refCount == 1 && identity->m_type == OpType::Identity);
    Require(_ZNK7WebCore26IdentityTransformOperation10isIdentityEv(identity));
    Require(VirtualIsIdentity(identity));
    Require(!VirtualIsAffectedByTransformOrigin(identity));
    Require(VirtualIsRepresentableIn2D(identity));
    Require(VirtualPrimitiveType(identity) == OpType::Identity);
    Require(DumpToString(identity, _ZNK7WebCore26IdentityTransformOperation4dumpERN3WTF10TextStreamE) == "identity");

    TransformationMatrix matrix;
    matrix.m_matrix[3][0] = 7.0;
    const WebCore::FloatSize box{10.0f, 10.0f};
    Require(!_ZNK7WebCore26IdentityTransformOperation5applyERNS_20TransformationMatrixERKNS_9FloatSizeE(identity, matrix, box));
    Require(matrix.m_matrix[3][0] == 7.0 && matrix.m_matrix[0][0] == 1.0);

    auto* clone = AsIdentity(_ZNK7WebCore26IdentityTransformOperation5cloneEv(identity));
    Require(clone != identity && clone->m_type == OpType::Identity);
    Require(_ZNK7WebCore26IdentityTransformOperationeqERKNS_18TransformOperationE(identity, *clone));
    auto* scale = CreateScale(1.0, 1.0, 1.0, OpType::Scale);
    Require(!_ZNK7WebCore26IdentityTransformOperationeqERKNS_18TransformOperationE(identity, *scale));

    auto* blended = _ZN7WebCore26IdentityTransformOperation5blendEPKNS_18TransformOperationEdb(identity, scale, 0.5, false).m_ptr;
    Require(blended == identity && identity->m_refCount == 2);
    identity->deref();
    Require(identity->m_refCount == 1);

    IdentityTransformOperation stack{};
    _ZN7WebCore26IdentityTransformOperationC2Ev(&stack);
    Require(stack.m_refCount == 1 && stack.m_type == OpType::Identity);
    _ZN7WebCore26IdentityTransformOperationD1Ev(&stack);

    Require(ThrowsInvalid([] { _ZN7WebCore26IdentityTransformOperationC1Ev(nullptr); }));
    Require(ThrowsInvalid([] { _ZNK7WebCore26IdentityTransformOperation10isIdentityEv(nullptr); }));
    Require(ThrowsInvalid([] { _ZN7WebCore26IdentityTransformOperation5blendEPKNS_18TransformOperationEdb(nullptr, nullptr, 0.0, false); }));

    Destroy(clone);
    Destroy(scale);
    _ZN7WebCore26IdentityTransformOperationD0Ev(identity);
}

struct GuardedPages {
    unsigned char* base = nullptr;
    std::size_t pageSize = 0;

    GuardedPages() {
#ifdef _WIN32
        SYSTEM_INFO info{};
        GetSystemInfo(&info);
        pageSize = info.dwPageSize;
        base = static_cast<unsigned char*>(VirtualAlloc(nullptr, pageSize * 3, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        Require(base != nullptr);
        DWORD previous = 0;
        Require(VirtualProtect(base + pageSize, pageSize, PAGE_READONLY, &previous) != 0);
        Require(VirtualProtect(base + pageSize * 2, pageSize, PAGE_NOACCESS, &previous) != 0);
#else
        const long size = sysconf(_SC_PAGESIZE);
        Require(size > 0);
        pageSize = static_cast<std::size_t>(size);
        void* mapped = mmap(nullptr, pageSize * 3, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        Require(mapped != MAP_FAILED);
        base = static_cast<unsigned char*>(mapped);
        Require(mprotect(base + pageSize, pageSize, PROT_READ) == 0);
        Require(mprotect(base + pageSize * 2, pageSize, PROT_NONE) == 0);
#endif
    }

    GuardedPages(const GuardedPages&) = delete;
    GuardedPages& operator=(const GuardedPages&) = delete;

    ~GuardedPages() {
        if (!base) return;
#ifdef _WIN32
        VirtualFree(base, 0, MEM_RELEASE);
#else
        munmap(base, pageSize * 3);
#endif
    }

    unsigned char* ReadOnly() const { return base + pageSize; }
    unsigned char* Guard() const { return base + pageSize * 2; }
};

void TestGuestPointers() {
    GuardedPages pages;
    auto* guardSkew = reinterpret_cast<SkewTransformOperation*>(pages.Guard());
    auto* roSkew = reinterpret_cast<SkewTransformOperation*>(pages.ReadOnly());
    auto* guardScale = reinterpret_cast<ScaleTransformOperation*>(pages.Guard());
    auto* roScale = reinterpret_cast<ScaleTransformOperation*>(pages.ReadOnly());
    auto* roIdentity = reinterpret_cast<IdentityTransformOperation*>(pages.ReadOnly());
    auto* guardBase = reinterpret_cast<const TransformOperation*>(pages.Guard());
    auto* guardMatrix = reinterpret_cast<TransformationMatrix*>(pages.Guard());
    auto* roMatrix = reinterpret_cast<TransformationMatrix*>(pages.ReadOnly());
    auto* roStream = reinterpret_cast<TextStream*>(pages.ReadOnly());
    const WebCore::FloatSize box{1.0f, 1.0f};

    auto* skew = CreateSkew(1.0, 2.0, OpType::Skew);
    auto* scale = CreateScale(2.0, 2.0, 2.0, OpType::Scale3D);

    Require(ThrowsNotImplemented([&] { _ZN7WebCore22SkewTransformOperationC1EddNS_18TransformOperation13OperationTypeE(guardSkew, 1.0, 2.0, OpType::Skew); }));
    Require(ThrowsNotImplemented([&] { _ZN7WebCore22SkewTransformOperationC1EddNS_18TransformOperation13OperationTypeE(roSkew, 1.0, 2.0, OpType::Skew); }));
    Require(ThrowsNotImplemented([&] { _ZNK7WebCore22SkewTransformOperation6angleXEv(guardSkew); }));
    Require(ThrowsNotImplemented([&] { _ZNK7WebCore22SkewTransformOperationeqERKNS_18TransformOperationE(skew, *guardBase); }));
    Require(ThrowsNotImplemented([&] { _ZNK7WebCore22SkewTransformOperation5applyERNS_20TransformationMatrixERKNS_9FloatSizeE(skew, *guardMatrix, box); }));
    Require(ThrowsNotImplemented([&] { _ZNK7WebCore22SkewTransformOperation5applyERNS_20TransformationMatrixERKNS_9FloatSizeE(skew, *roMatrix, box); }));
    Require(ThrowsNotImplemented([&] { _ZNK7WebCore22SkewTransformOperation4dumpERN3WTF10TextStreamE(skew, *roStream); }));
    Require(ThrowsNotImplemented([&] { _ZN7WebCore22SkewTransformOperation5blendEPKNS_18TransformOperationEdb(skew, guardBase, 0.5, false); }));
    Require(ThrowsNotImplemented([&] { _ZN7WebCore22SkewTransformOperation5blendEPKNS_18TransformOperationEdb(guardSkew, nullptr, 0.5, false); }));

    Require(ThrowsNotImplemented([&] { _ZN7WebCore23ScaleTransformOperationC1EdddNS_18TransformOperation13OperationTypeE(roScale, 1.0, 1.0, 1.0, OpType::Scale); }));
    Require(ThrowsNotImplemented([&] { _ZNK7WebCore23ScaleTransformOperation1xEv(guardScale); }));
    Require(ThrowsNotImplemented([&] { _ZNK7WebCore23ScaleTransformOperation5applyERNS_20TransformationMatrixERKNS_9FloatSizeE(scale, *roMatrix, box); }));
    Require(ThrowsNotImplemented([&] { _ZN7WebCore23ScaleTransformOperation5blendEPKNS_18TransformOperationEdb(scale, guardBase, 0.5, false); }));
    Require(ThrowsNotImplemented([&] { _ZN7WebCore20TransformationMatrix7scale3dEddd(roMatrix, 1.0, 1.0, 1.0); }));
    Require(ThrowsNotImplemented([&] { _ZN7WebCore20TransformationMatrix7scale3dEddd(guardMatrix, 1.0, 1.0, 1.0); }));

    Require(ThrowsNotImplemented([&] { _ZN7WebCore26IdentityTransformOperationC1Ev(roIdentity); }));
    Require(ThrowsNotImplemented([&] { _ZN7WebCore26IdentityTransformOperation5blendEPKNS_18TransformOperationEdb(roIdentity, nullptr, 0.0, false); }));

    Require(skew->m_refCount == 1 && skew->m_angleX == 1.0);
    Require(scale->m_refCount == 1 && scale->m_x == 2.0);
    Destroy(skew);
    Destroy(scale);
}

}  // namespace

int main() {
    TestScale3d();
    TestSkew();
    TestScale();
    TestIdentity();
    TestGuestPointers();
    std::puts("Scale/Skew/Identity TransformOperation tests passed");
    return 0;
}
