// podio_helpers.hpp — small functions the reader and every writer use on a podio::Frame.
//
// get_optional_collection: a collection by name, or nullptr when the frame lacks it or stores
//   a different type. Collection sets differ between eic_xl versions, so absence is expected.
// event_number_of: EventHeader.eventNumber of a frame; throws when the frame has no EventHeader.
// event_weight_of: the generator weight of the (signal) event of a frame.
// SkipNotes: prints "[skip] <collection>: <why>" once per collection name, so a per-event skip
//   does not flood the log. Each writer owns one (the macros used a function-local static set).
#pragma once

#include <edm4hep/EventHeaderCollection.h>
#include <fmt/core.h>
#include <podio/Frame.h>

#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

template <typename CollectionT>
const CollectionT* get_optional_collection(const podio::Frame& frame, const std::string& name) {
    const podio::CollectionBase* collection = frame.get(name);
    return collection ? dynamic_cast<const CollectionT*>(collection) : nullptr;
}

// The far-forward ZDC Λ (n γ γ) collection, newest name first: ReconstructedLambdaCandidates since
// EICrecon 1.44 (2026-12 campaign), ReconstructedLambdas before. The decay products follow the same
// rename (ReconstructedLambdaCandidateDecayProductsCM / ReconstructedLambdaDecayProductsCM).
inline const std::vector<std::string>& far_forward_lambda_collections() {
    static const std::vector<std::string> names = {"ReconstructedLambdaCandidates", "ReconstructedLambdas"};
    return names;
}

/// The first collection of `names` that the frame holds with the requested type, or nullptr.
template <typename CollectionT>
const CollectionT* get_first_collection(const podio::Frame& frame, const std::vector<std::string>& names) {
    for (const std::string& name : names) {
        if (const auto* collection = get_optional_collection<CollectionT>(frame, name)) return collection;
    }
    return nullptr;
}

inline uint64_t event_number_of(const podio::Frame& frame, const std::string& file_path, uint64_t entry_index) {
    const auto* headers = get_optional_collection<edm4hep::EventHeaderCollection>(frame, "EventHeader");
    if (!headers || headers->empty()) {
        throw std::runtime_error(fmt::format(
            "{}: entry {} has no EventHeader; the event number cannot be read and pairing cannot be verified",
            file_path, entry_index));
    }
    return static_cast<uint64_t>((*headers)[0].getEventNumber());
}

/// The generator weight of the event; for a background-mixed frame, of its signal event.
///
/// npsim stores the HepMC weights both in EventHeader.weight and in the frame parameter
/// "EventWeights". TimeframeBuilder leaves EventHeader.weight at 0 and appends the EventWeights of
/// every merged event, the signal first: the parameter is read first, the header is the fallback.
inline std::optional<double> event_weight_of(const podio::Frame& frame) {
    const auto weights = frame.getParameter<std::vector<double>>("EventWeights");
    if (weights && !weights->empty()) return weights->front();
    const auto* headers = get_optional_collection<edm4hep::EventHeaderCollection>(frame, "EventHeader");
    if (headers && !headers->empty()) return (*headers)[0].getWeight();
    return std::nullopt;
}

class SkipNotes {
public:
    void note(const std::string& collection_name, const std::string& why) {
        if (already_noted_.insert(collection_name).second) {
            fmt::print("[skip] {}: {} (expected for some eic_xl versions)\n", collection_name, why);
        }
    }

private:
    std::set<std::string> already_noted_;
};
