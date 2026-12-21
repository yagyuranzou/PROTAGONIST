#include "protagonist/multi_domain_adapters.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace protagonist::time;
using namespace protagonist::time::adapters;
namespace post = protagonist::post;

template<class F> bool throws(F&& f) {
    try { f(); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    NativeAutomationLane native{
        "automation-A", "filter.cutoff", post::Interpolation::Linear,
        {{10,0,0.25},{20,1,0.75}}
    };
    const auto imported = import_automation(native, 10, Rational(1,100), Rational(2));
    assert(imported.points.size() == 2);
    assert(imported.points[0].document_seconds == Rational(2));
    assert(imported.points[1].document_seconds == Rational(21,10));
    assert(imported.points[0].value == 0.25 && imported.points[1].value == 0.75);

    const auto exact = export_automation(imported, true);
    assert(exact.points.size() == 2);
    assert(exact.points[0].native_position == 10 && exact.points[1].native_position == 20);
    assert(exact.points[0].quality == MappingQuality::Exact);
    assert(exact.points[0].quantization_error == Rational(0));

    auto fractional = imported;
    fractional.points[0].document_seconds = Rational(2005,1000);
    assert(throws([&] { (void)export_automation(fractional, true); }));
    const auto quantized = export_automation(fractional, false, RoundingMode::NearestTiesAway);
    assert(quantized.points[0].native_position == 11);
    assert(quantized.points[0].quality == MappingQuality::Quantized);
    assert(quantized.points[0].quantization_error == Rational(1,2));

    assert(throws([] {
        (void)import_automation(NativeAutomationLane{"a","x",post::Interpolation::Linear,{}},
                               0, Rational(0));
    }));
    assert(throws([] {
        (void)import_automation(NativeAutomationLane{"a","x",post::Interpolation::Linear,
                               {{1,0,std::nan("")}}}, 0, Rational(1));
    }));
    assert(throws([] {
        (void)import_automation(NativeAutomationLane{"a","x",static_cast<post::Interpolation>(9),{}},
                               0, Rational(1));
    }));

    auto collapsed = imported;
    collapsed.seconds_per_unit = Rational(1,100);
    collapsed.document_placement = Rational(2);
    collapsed.source_origin = 0;
    collapsed.points = {{Rational(2001,1000),0,0.1},{Rational(2004,1000),1,0.2}};
    assert(throws([&] { (void)export_automation(collapsed, false, RoundingMode::TowardZero); }));

    auto bad_sequence = imported;
    bad_sequence.points[1].sequence = 0;
    assert(throws([&] { (void)export_automation(bad_sequence, true); }));

    std::cout << "Phase 07 automation adapter tests passed\n";
    return 0;
}
