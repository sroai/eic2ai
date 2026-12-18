
#pragma once

#include "Writer.hpp"

#include <edm4eic/CalorimeterHitCollection.h>
#include <edm4eic/ClusterCollection.h>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <tuple>

#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class CaloClusterHitsWriter : public Writer {
public:
	std::string role() const override { return "calo_cluster_hits"; }

	Needs needs() const override { return Needs{.reco = true, .sim = false}; }

	std::string csv_header() const override {
		// clang-format off
        const std::vector<std::string> header = {
            "evt",

            // Cluster fields
            "clu_index",
            "clu_collection",
            "clu_first_cell_id",
            "clu_system_id",
            "clu_system_name",
            "clu_type",
            "clu_energy",
            "clu_energy_err",
            "clu_time",
            "clu_time_err",
            "clu_nhits",
            "clu_pos_x",
            "clu_pos_y",
            "clu_pos_z",
            "clu_pos_err_xx",
            "clu_pos_err_yy",
            "clu_pos_err_zz",
            "clu_theta",
            "clu_phi",

            // Reconstructed hit fields
            "cal_hit_collection",
            "cal_hit_collection_id",
            "cal_hit_index",
            "cal_hit_cell_id",
            "cal_hit_system_id",
            "cal_hit_system_name",
            "cal_hit_pos_x",
            "cal_hit_pos_y",
            "cal_hit_pos_z",
            "cal_hit_energy",
            "cal_hit_energy_err",
            "cal_hit_time",
            "cal_hit_time_err"
        };
		// clang-format on

		return fmt::format("{}", fmt::join(header, ","));
	}

	std::vector<std::string> collections() const override {
		std::vector<std::string> names = cluster_names();

		const auto &hits = hit_collection_candidates();

		names.insert(names.end(), hits.begin(), hits.end());

		return names;
	}

private:
	using HitCollectionNames = std::unordered_map<uint32_t, std::string>;

	uint64_t unavailable_hits_ = 0;
	uint64_t empty_clusters_ = 0;
	uint64_t unknown_hit_collections_ = 0;

	struct Record {
		uint64_t evt;

		// Cluster fields
		int64_t clu_index = -1;
		std::string clu_collection;

		uint64_t clu_first_cell_id;
		uint64_t clu_system_id;
		std::string clu_system_name;

		int32_t clu_type;
		float clu_energy;	  // [GeV]
		float clu_energy_err; // [GeV]
		float clu_time;		  // [ns]
		float clu_time_err;	  // [ns]
		uint32_t clu_nhits;

		float clu_pos_x; // [mm]
		float clu_pos_y;
		float clu_pos_z;

		float clu_pos_err_xx; // [mm^2]
		float clu_pos_err_yy;
		float clu_pos_err_zz;

		float clu_theta; // [rad]
		float clu_phi;	 // [rad]

		// Reconstructed calorimeter hit
		std::string cal_hit_collection;
		uint32_t cal_hit_collection_id;
		int32_t cal_hit_index;
		uint64_t cal_hit_cell_id;

		uint64_t cal_hit_system_id;
		std::string cal_hit_system_name;

		float cal_hit_pos_x; // [mm]
		float cal_hit_pos_y;
		float cal_hit_pos_z;

		float cal_hit_energy;	  // [GeV]
		float cal_hit_energy_err; // [GeV]
		float cal_hit_time;		  // [ns]
		float cal_hit_time_err;	  // [ns]

		std::string csv_line() const {
			// clang-format off
            const auto fields = std::make_tuple(
                evt,

                // Cluster fields
                clu_index,
                clu_collection,
                clu_first_cell_id,
                clu_system_id,
                clu_system_name,
                clu_type,
                clu_energy,
                clu_energy_err,
                clu_time,
                clu_time_err,
                clu_nhits,
                clu_pos_x,
                clu_pos_y,
                clu_pos_z,
                clu_pos_err_xx,
                clu_pos_err_yy,
                clu_pos_err_zz,
                clu_theta,
                clu_phi,

                // Reconstructed hit fields
                cal_hit_collection,
                cal_hit_collection_id,
                cal_hit_index,
                cal_hit_cell_id,
                cal_hit_system_id,
                cal_hit_system_name,
                cal_hit_pos_x,
                cal_hit_pos_y,
                cal_hit_pos_z,
                cal_hit_energy,
                cal_hit_energy_err,
                cal_hit_time,
                cal_hit_time_err
            );
			// clang-format on

			return fmt::format("{}", fmt::join(fields, ","));
		}
	};

	static const std::vector<std::string> &cluster_names() {
		static const std::vector<std::string> names = {
			"B0ECalClusters",

			"EcalBarrelClusters",
			"EcalBarrelImagingClusters",
			"EcalBarrelScFiClusters",
			"EcalBarrelScFiTopoClusters",
			"EcalBarrelTruthClusters",

			"EcalEndcapNClusters",
			"EcalEndcapNSplitMergeClusters",
			"EcalEndcapNTruthClusters",

			"EcalEndcapPClusters",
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
			"HcalBarrelSplitMergeClusters",
			"HcalBarrelTruthClusters",

			"HcalEndcapNClusters",
			"HcalEndcapNSplitMergeClusters",
			"HcalEndcapNTruthClusters",

			"HcalEndcapPInsertClusters",

			"LFHCALClusters",
			"LFHCALSplitMergeClusters"
		};

		return names;
	}

	static const std::vector<std::string> &hit_collection_candidates() {
		static const auto names = [] {
			const std::vector<std::string> detectors = {
				"B0ECal",	   "EcalBarrel",		"EcalBarrelImaging", "EcalBarrelScFi", "EcalEndcapN",
				"EcalEndcapP", "EcalFarForwardZDC", "EcalLumiSpec",		 "HcalBarrel",	   "HcalEndcapN",
				"HcalEndcapP", "HcalEndcapPInsert", "HcalFarForwardZDC", "LFHCAL"
			};

			std::vector<std::string> result;
			result.reserve(detectors.size() * 3);

			for (const auto &detector : detectors) {
				result.push_back(detector + "RecHits");
			}

			return result;
		}();

		return names;
	}

	HitCollectionNames hit_collection_names(const podio::Frame &reco) {
		HitCollectionNames result;

		const auto &candidates = hit_collection_candidates();

		result.reserve(candidates.size());

		for (const auto &name : candidates) {
			const auto *hits = get_optional_collection<edm4eic::CalorimeterHitCollection>(reco, name);

			if (!hits || hits->empty())
				continue;

			const auto id = (*hits)[0].getObjectID();

			result.emplace(id.collectionID, name);
		}

		return result;
	}

	void write_event(const EventInputs &inputs) override {
		const auto &reco = *inputs.reco;
		const uint64_t evt = inputs.entry_index;

		const auto collection_names = hit_collection_names(reco);

		for (const auto &name : cluster_names()) {
			write_cluster_collection(reco, name, evt, collection_names);
		}
	}

	void write_cluster_collection(
		const podio::Frame &reco, const std::string &cluster_name, uint64_t evt,
		const HitCollectionNames &collection_names
	) {
		const auto *clusters = get_optional_collection<edm4eic::ClusterCollection>(reco, cluster_name);

		if (!clusters) {
			skip_notes.note(cluster_name, "cluster collection not in reco file");
			return;
		}

		for (const auto &cluster : *clusters) {
			const auto hits = cluster.getHits();

			if (hits.empty()) {
				++empty_clusters_;
				continue;
			}

			// Fill cluster fields once per cluster.
			Record cluster_record{};
			cluster_record.evt = evt;

			fill_cluster_record(cluster_record, cluster_name, cluster);

			for (const auto &hit : hits) {
				if (!hit.isAvailable()) {
					++unavailable_hits_;
					continue;
				}

				const auto hid = hit.getObjectID();

				const auto name = collection_names.find(hid.collectionID);

				const bool known = name != collection_names.end();

				if (!known)
					++unknown_hit_collections_;

				// Copy cluster fields and populate hit fields.
				Record record = cluster_record;

				fill_hit_record(record, known ? name->second : "", hit);

				write_row(record.csv_line());
			}
		}
	}

	std::string summary_notes() const override {
		return fmt::format(
			"empty clusters: {}; "
			"unavailable hit relations: {}; "
			"unknown hit collections: {}",
			empty_clusters_, unavailable_hits_, unknown_hit_collections_
		);
	}

	void fill_cluster_record(Record &record, const std::string &cluster_name, const edm4eic::Cluster &cluster) {
		record.clu_index = cluster.getObjectID().index;
		record.clu_collection = cluster_name;

		uint64_t first_cell_id = 0;

		for (const auto &hit : cluster.getHits()) {
			if (hit.isAvailable() && hit.getCellID() != 0) {
				first_cell_id = hit.getCellID();
				break;
			}
		}

		const SystemInfo system = system_of(first_cell_id);

		record.clu_first_cell_id = first_cell_id;
		record.clu_system_id = system.id;
		record.clu_system_name = system.name;

		record.clu_type = cluster.getType();
		record.clu_energy = cluster.getEnergy();
		record.clu_energy_err = cluster.getEnergyError();
		record.clu_time = cluster.getTime();
		record.clu_time_err = cluster.getTimeError();
		record.clu_nhits = cluster.getNhits();

		const auto pos = cluster.getPosition();

		record.clu_pos_x = pos.x;
		record.clu_pos_y = pos.y;
		record.clu_pos_z = pos.z;

		const auto pos_err = cluster.getPositionError();

		record.clu_pos_err_xx = pos_err.xx;
		record.clu_pos_err_yy = pos_err.yy;
		record.clu_pos_err_zz = pos_err.zz;

		record.clu_theta = cluster.getIntrinsicTheta();
		record.clu_phi = cluster.getIntrinsicPhi();
	}

	void fill_hit_record(Record &record, const std::string &collection_name, const edm4eic::CalorimeterHit &hit) {
		const auto id = hit.getObjectID();

		record.cal_hit_collection = collection_name;
		record.cal_hit_collection_id = id.collectionID;
		record.cal_hit_index = id.index;
		record.cal_hit_cell_id = hit.getCellID();

		const SystemInfo system = system_of(record.cal_hit_cell_id);

		record.cal_hit_system_id = system.id;
		record.cal_hit_system_name = system.name;

		const auto pos = hit.getPosition();

		record.cal_hit_pos_x = pos.x;
		record.cal_hit_pos_y = pos.y;
		record.cal_hit_pos_z = pos.z;

		record.cal_hit_energy = hit.getEnergy();
		record.cal_hit_energy_err = hit.getEnergyError();
		record.cal_hit_time = hit.getTime();
		record.cal_hit_time_err = hit.getTimeError();
	}
};
