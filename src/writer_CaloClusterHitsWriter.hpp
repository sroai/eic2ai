// Direct Cluster::getHits() membership with cluster association metadata and sim-cell truth.
// Hit object IDs identify membership. Cell IDs match the hit to simulation truth.
#pragma once

#include "Writer.hpp"
#include "calorimeter_truth.hpp"

#include <edm4eic/CalorimeterHitCollection.h>
#include <edm4eic/ClusterCollection.h>
#include <edm4eic/MCRecoClusterParticleAssociationCollection.h>
#include <fmt/core.h>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

class CaloClusterHitsWriter : public Writer {
public:
    std::string role() const override { return "calo_cluster_hits"; }
    Needs needs() const override { return Needs{.reco = true, .sim = true}; }

    std::string csv_header() const override {
        return "evt,clu_index,clu_link_index,clu_collection,clu_collection_id,"
               "clu_first_cell_id,clu_system_id,clu_system_name,clu_type,clu_energy,"
               "clu_energy_err,clu_time,clu_time_err,clu_nhits,clu_pos_x,"
               "clu_pos_y,clu_pos_z,clu_pos_err_xx,clu_pos_err_yy,clu_pos_err_zz,"
               "clu_theta,clu_phi,clu_assoc_weight,cal_hit_collection,cal_hit_collection_id,"
               "cal_hit_index,cal_hit_cell_id,cal_hit_system_id,cal_hit_system_name,cal_hit_pos_x,"
               "cal_hit_pos_y,cal_hit_pos_z,cal_hit_energy,cal_hit_energy_err,cal_hit_time,"
               "cal_hit_time_err,cal_hit_sim_energy,cal_hit_sim_time,cal_hit_n_contrib,cal_hit_label_purity,"
               "cal_hit_prt_index,cal_hit_prt_pdg,cal_hit_prt_gen_status,cal_hit_prt_origin,cal_hit_prt_energy,"
               "cal_hit_prt_charge,cal_hit_prt_mom_x,cal_hit_prt_mom_y,cal_hit_prt_mom_z,cal_hit_prt_vtx_time,"
               "cal_hit_prt_vtx_pos_x,cal_hit_prt_vtx_pos_y,cal_hit_prt_vtx_pos_z,cal_hit_prt_end_pos_x,cal_hit_prt_end_pos_y,"
               "cal_hit_prt_end_pos_z,cal_hit_prt_primary_index,cal_hit_prt_primary_pdg,cal_hit_prt_primary_child_index,cal_hit_prt_primary_child_pdg";
    }

    std::vector<std::string> collections() const override {
        std::vector<std::string> names = {"MCParticles"};
        for (const auto& name : cluster_names()) {
            names.push_back(name);
            names.push_back(association_name(name));
        }
        for (const auto& detector : detectors()) {
            names.push_back(detector + "RecHits");
            names.push_back(detector + "Hits");
            names.push_back(detector + "HitsContributions");
        }
        for (const auto& truth : reco_frame_truth()) {
            names.push_back(truth.sim_hits);
            names.push_back(truth.contributions);
        }
        return names;
    }

private:
    struct ClusterLink {
        int32_t index; // Index in the association collection corresponding to clu_collection.
        float weight;  // Cluster to MC particle association weight.
    };

    struct RecHitCollection {
        std::string name;
        CalorimeterSimCells sim_by_cell;
        std::unordered_map<uint64_t, CalorimeterCellTruth> truth_by_cell;
    };
    using RecHitCollections = std::unordered_map<uint32_t, RecHitCollection>;

    static const std::vector<std::string>& cluster_names() {
        static const std::vector<std::string> names = {
            "B0ECalClusters",

            "EcalBarrelClusters",
            "EcalBarrelExpectedClusters",
            "EcalBarrelRemnantClusters",
            "EcalBarrelImagingClusters",
            "EcalBarrelScFiClusters",
            "EcalBarrelScFiTopoClusters",
            "EcalBarrelTruthClusters",

            "EcalEndcapNClusters",
            "EcalEndcapNExpectedClusters",
            "EcalEndcapNRemnantClusters",
            "EcalEndcapNSplitMergeClusters",
            "EcalEndcapNTruthClusters",

            "EcalEndcapPClusters",
            "EcalEndcapPExpectedClusters",
            "EcalEndcapPRemnantClusters",
            "EcalEndcapPSplitMergeClusters",
            "EcalEndcapPTruthClusters",

            "EcalFarForwardZDCClusters",
            "EcalFarForwardZDCTruthClusters",

            "HcalFarForwardZDCClusters",
            "HcalFarForwardZDCClustersBaseline",
            "HcalFarForwardZDCTruthClusters",

            "EcalLumiSpecClusters",
            "EcalLumiSpecTruthClusters",

            "HcalBarrelClusters",
            "HcalBarrelExpectedClusters",
            "HcalBarrelRemnantClusters",
            "HcalBarrelSplitMergeClusters",
            "HcalBarrelTruthClusters",

            "HcalEndcapNClusters",
            "HcalEndcapNExpectedClusters",
            "HcalEndcapNRemnantClusters",
            "HcalEndcapNSplitMergeClusters",
            "HcalEndcapNTruthClusters",

            "HcalEndcapPInsertClusters",
            "HcalEndcapPInsertExpectedClusters",
            "HcalEndcapPInsertRemnantClusters",

            "LFHCALClusters",
            "LFHCALExpectedClusters",
            "LFHCALRemnantClusters",
            "LFHCALSplitMergeClusters"
        };

        return names;
    }

    static const std::vector<std::string>& detectors() {
        static const std::vector<std::string> names = {
            "B0ECal", "EcalBarrel", "EcalBarrelImaging", "EcalBarrelScFi",
            "EcalEndcapN", "EcalEndcapP", "EcalFarForwardZDC", "EcalLumiSpec",
            "HcalBarrel", "HcalEndcapN", "HcalEndcapP", "HcalEndcapPInsert",
            "HcalFarForwardZDC", "LFHCAL",
        };
        return names;
    }

    static std::string association_name(std::string cluster_name) {
        return cluster_name.replace(cluster_name.find("Clusters"), 8, "ClusterAssociations");
    }

    RecHitCollections rec_hit_collections(const EventInputs& inputs) {
        RecHitCollections result;
        for (const auto& detector : detectors()) {
            auto rec_name = detector + "RecHits";
            const auto* hits = get_optional_collection<edm4eic::CalorimeterHitCollection>(*inputs.reco, rec_name);
            if (!hits || hits->empty()) continue;

            const auto* sim_hits = reco_frame_calorimeter_sim_hits(*inputs.reco, rec_name, skip_notes);
            if (!sim_hits) {
                sim_hits = get_optional_collection<edm4hep::SimCalorimeterHitCollection>(*inputs.sim, detector + "Hits");
            }
            RecHitCollection collection;
            collection.name = std::move(rec_name);
            if (sim_hits) collection.sim_by_cell = index_calorimeter_sim_cells(*sim_hits);
            result.emplace(hits->getID(), std::move(collection));
        }
        return result;
    }

    void write_event(const EventInputs& inputs) override {
        auto rec_hits = rec_hit_collections(inputs);
        for (const auto& name : cluster_names()) {
            const auto* clusters = get_optional_collection<edm4eic::ClusterCollection>(*inputs.reco, name);
            if (!clusters || clusters->empty()) continue;

            std::unordered_map<int32_t, std::vector<ClusterLink>> links_by_cluster;
            const auto* associations = get_optional_collection<edm4eic::MCRecoClusterParticleAssociationCollection>(
                *inputs.reco, association_name(name));
            if (associations) {
                for (const auto& assoc : *associations) {
                    const auto cluster = assoc.getRec();
                    if (!cluster.isAvailable() || cluster.getObjectID().collectionID != clusters->getID()) continue;
                    if (!assoc.getSim().isAvailable()) continue;
                    links_by_cluster[cluster.getObjectID().index].push_back({assoc.getObjectID().index, assoc.getWeight()});
                }
            }

            for (const auto& cluster : *clusters) {
                const auto link = links_by_cluster.find(cluster.getObjectID().index);
                write_cluster(inputs.entry_index, name, cluster,
                              link == links_by_cluster.end() ? nullptr : &link->second, rec_hits);
            }
        }
    }

    void write_cluster(uint64_t evt, const std::string& name, const edm4eic::Cluster& cluster,
                       const std::vector<ClusterLink>* links, RecHitCollections& rec_hits) {
        const auto cid = cluster.getObjectID();
        const auto hits = cluster.getHits();
        uint64_t first_cell = 0;
        for (const auto& hit : hits) {
            if (hit.isAvailable() && rec_hits.contains(hit.getObjectID().collectionID) && hit.getCellID() != 0) {
                first_cell = hit.getCellID();
                break;
            }
        }

        std::string cluster_fields;
        std::unordered_set<uint64_t> seen_hits;
        for (const auto& hit : hits) {
            if (!hit.isAvailable()) continue;
            const auto hid = hit.getObjectID();
            const auto rec = rec_hits.find(hid.collectionID);
            if (rec == rec_hits.end()) continue;
            const uint64_t key = (uint64_t(hid.collectionID) << 32) | uint32_t(hid.index);
            if (!seen_hits.insert(key).second) continue;

            if (cluster_fields.empty()) cluster_fields = format_cluster(cluster, first_cell);
            const auto hit_fields = format_hit(hit, rec->second);
            if (links) {
                for (const auto& link : *links) {
                    write_row(fmt::format("{},{},{},{},{},{},{},{}", evt, cid.index, link.index, name,
                                          cid.collectionID, cluster_fields, link.weight, hit_fields));
                }
            } else {
                write_row(fmt::format("{},{},-1,{},{},{},0,{}", evt, cid.index, name,
                                      cid.collectionID, cluster_fields, hit_fields));
            }
        }
    }

    std::string format_cluster(const edm4eic::Cluster& cluster, uint64_t first_cell) {
        const auto system = system_of(first_cell);
        const auto position = cluster.getPosition();
        const auto error = cluster.getPositionError();
        return fmt::format("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
                           first_cell, system.id, system.name, cluster.getType(),
                           cluster.getEnergy(), cluster.getEnergyError(), cluster.getTime(), cluster.getTimeError(),
                           cluster.getNhits(), position.x, position.y, position.z, error.xx, error.yy, error.zz,
                           cluster.getIntrinsicTheta(), cluster.getIntrinsicPhi());
    }

    std::string format_hit(const edm4eic::CalorimeterHit& hit, RecHitCollection& collection) {
        const auto id = hit.getObjectID();
        const auto cell_id = hit.getCellID();
        const auto system = system_of(cell_id);
        const auto position = hit.getPosition();

        auto [cached, inserted] = collection.truth_by_cell.try_emplace(cell_id);
        if (inserted) {
            const auto match = collection.sim_by_cell.find(cell_id);
            if (match != collection.sim_by_cell.end()) label_calorimeter_sim_cell(match->second, cached->second);
        }
        const auto& t = cached->second;

        return fmt::format("{},{},{},{},{},{},{},{},{},{},{},{},{}," // Reconstructed hit.
                           "{},{},{},{},"                          // Simulated cell.
                           "{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}," // Representative particle.
                           "{},{},{},{}",                         // Particle ancestry.
                           collection.name, id.collectionID, id.index, cell_id, system.id, system.name,
                           position.x, position.y, position.z,
                           hit.getEnergy(), hit.getEnergyError(), hit.getTime(), hit.getTimeError(),
                           t.sim_energy, t.sim_time, t.n_contrib, t.label_purity,
                           t.prt_index, t.prt_pdg, t.prt_gen_status, t.prt_origin, t.prt_energy, t.prt_charge,
                           t.prt_mom_x, t.prt_mom_y, t.prt_mom_z,
                           t.prt_vtx_time, t.prt_vtx_pos_x, t.prt_vtx_pos_y, t.prt_vtx_pos_z,
                           t.prt_end_pos_x, t.prt_end_pos_y, t.prt_end_pos_z,
                           t.prt_primary_index, t.prt_primary_pdg, t.prt_primary_child_index, t.prt_primary_child_pdg);
    }
};
