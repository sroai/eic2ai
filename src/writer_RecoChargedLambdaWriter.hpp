// writer_RecoChargedLambdaWriter.hpp — CSV role "reco_charged_lambda": one row per far-forward Λ → p π⁻ candidate.
//
// Needs: reco. Collections read: ReconstructedChargedLambdas and
// ReconstructedTruthSeededChargedLambdas (EICrecon ChargedLambdaReconstruction, from 1.44) and,
// through the particles relation, the daughters: the proton from ReconstructedChargedParticles
// (ReconstructedTruthSeededChargedParticles for the truth-seeded collection),
// ForwardRomanPotRecParticles or ForwardOffMRecParticles, the π⁻ from the charged particles.
// Columns: evt, then for the Λ (lam), the proton (prot) and the π⁻ (pimin) the name of the
// collection the particle is stored in and the 27-column reconstructed particle block of
// reco_ff_lambda: identity, kinematics, reference point, PID, relation counts, 4×4 covariance.
//
// The algorithm keeps every pairing that passes its selection, so one event can hold several
// candidates and one daughter can appear in several rows. lam_ref_pos is the midpoint of the
// closest approach of the two daughter lines (the decay vertex proxy); lam_mass is the p π⁻
// invariant mass, inside the algorithm's window around the Λ mass.
// The algorithm attaches the proton first and the π⁻ second; a Λ with another number of
// daughters yields no row. Files reconstructed before EICrecon 1.44 have neither collection
// and give a header-only file.
#pragma once

#include "Writer.hpp"

#include <edm4eic/ReconstructedParticleCollection.h>
#include <fmt/core.h>

#include <string>
#include <vector>

class RecoChargedLambdaWriter : public Writer {
public:
    std::string role() const override { return "reco_charged_lambda"; }
    Needs needs() const override { return Needs{.reco = true, .sim = false}; }
    std::vector<std::string> collections() const override {
        std::vector<std::string> names = lambda_collections();
        for (const char* daughters : {"ReconstructedChargedParticles", "ReconstructedTruthSeededChargedParticles",
                                      "ForwardRomanPotRecParticles", "ForwardOffMRecParticles"}) {
            names.emplace_back(daughters);
        }
        return names;
    }

    std::string csv_header() const override {
        std::string header = "evt";
        for (const char* prefix : {"lam", "prot", "pimin"}) header += "," + particle_block_header(prefix);
        return header;
    }

private:
    static const std::vector<std::string>& lambda_collections() {
        static const std::vector<std::string> names = {"ReconstructedChargedLambdas", "ReconstructedTruthSeededChargedLambdas"};
        return names;
    }

    static std::string particle_block_header(const std::string& prefix) {
        return fmt::format("{0}_collection,{0}_index,{0}_pdg,{0}_charge,{0}_energy,{0}_mass,{0}_mom_x,{0}_mom_y,{0}_mom_z,"
                           "{0}_ref_pos_x,{0}_ref_pos_y,{0}_ref_pos_z,"
                           "{0}_pid_goodness,{0}_type,{0}_n_clusters,{0}_n_tracks,{0}_n_particles,{0}_n_particle_ids,"
                           "{0}_cov_xx,{0}_cov_xy,{0}_cov_xz,{0}_cov_yy,{0}_cov_yz,{0}_cov_zz,{0}_cov_xt,{0}_cov_yt,{0}_cov_zt,{0}_cov_tt", prefix);
    }

    /// The collection name and the 27 particle columns. The name comes from the frame, so a
    /// daughter says whether it is a central/B0 track, a Roman Pot or an off-momentum particle.
    static std::string particle_block(const podio::Frame& frame, const edm4eic::ReconstructedParticle& particle) {
        const auto momentum = particle.getMomentum();
        const auto reference = particle.getReferencePoint();
        const auto cov = particle.getCovMatrix();
        const std::string collection_name = frame.getName(particle.getObjectID().collectionID).value_or("");
        return fmt::format("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
            collection_name,
            particle.getObjectID().index, particle.getPDG(), particle.getCharge(), particle.getEnergy(), particle.getMass(),
            momentum.x, momentum.y, momentum.z, reference.x, reference.y, reference.z,
            particle.getGoodnessOfPID(), particle.getType(),
            particle.getClusters().size(), particle.getTracks().size(), particle.getParticles().size(), particle.getParticleIDs().size(),
            cov.xx, cov.xy, cov.xz, cov.yy, cov.yz, cov.zz, cov.xt, cov.yt, cov.zt, cov.tt);
    }

    void write_event(const EventInputs& inputs) override {
        const podio::Frame& reco = *inputs.reco;
        for (const std::string& collection_name : lambda_collections()) {
            const auto* lambdas = get_optional_collection<edm4eic::ReconstructedParticleCollection>(reco, collection_name);
            if (!lambdas) {
                skip_notes.note(collection_name, "collection not in file");
                continue;
            }
            for (const auto& lambda : *lambdas) {
                const auto daughters = lambda.getParticles();
                if (daughters.size() != 2) continue;
                const auto proton = daughters[0];   // ChargedLambdaReconstruction: proton first, π⁻ second
                const auto pion = daughters[1];
                write_row(fmt::format("{},{},{},{}", inputs.entry_index,
                                      particle_block(reco, lambda), particle_block(reco, proton), particle_block(reco, pion)));
            }
        }
    }
};
