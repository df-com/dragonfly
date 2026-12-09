// License: MIT License   See LICENSE.txt for the full license.
module;
#include <string>
#include <vector>
#include <httplib.h>
#include <SQLiteCpp/SQLiteCpp.h>

export module dragonfly:ContractSpec;

import :Config;
import :base;
import :Time;

export namespace dragonfly {

class ContractSpec {
public:
	struct Spec {
		std::string id;
		double contract_size = 0.0;
		std::string name;
	};
	std::vector<Spec> specs;
	ContractSpec() {
		httplib::Client cli(Config::instance().data_provider_addr(), 15000);
		std::string url = std::format("/contractspecs");

		std::string content;
		auto res = cli.Get(url.c_str(), [&](const char* data, size_t data_length) {
			content.assign(data, data_length);
		return true;
			});
		std::stringstream ss;
		ss << content;
		auto rows = get_cvs_rows(ss, '\t');
		for (int i = 1; i < rows.size(); i++) {
			auto& row = rows[i];
			Spec spec;
			spec.id = row[0];
			spec.contract_size = std::stod(row[1]);
			spec.name = row[2];
			specs.push_back(spec);
		}
		std::sort(specs.begin(), specs.end(),
			[](const Spec& a, const Spec& b) -> bool
			{
				return a.id < b.id;
			});
	}
	Spec GetSpecById(const std::string& id) {
		for (auto& s : specs) {
			if (to_upper_copy(s.id) == to_upper_copy(id) || to_upper_copy(id_without_slash(s.id)) == to_upper_copy(id)) {
				return s;
			}
			if ((id.rfind("r_", 0) == 0 || id.rfind("R_", 0) == 0) && (s.id == id.substr(2) || id_without_slash(s.id) == id.substr(2))) {
				return s;
			}
		}
		Spec ret;
		ret.id = id;
		ret.contract_size = 100.0;
		return ret;
		assert(false);
	}
	static ContractSpec& instance() {
		static std::mutex smu;
		smu.lock();
		static ContractSpec instance_;
		smu.unlock();
		return instance_;
	}
};

class StockSpec {
public:
	struct Spec {
		std::string id;
		std::string name;
	};
	std::vector<Spec> specs;
	StockSpec() {
		httplib::Client cli(Config::instance().data_provider_addr(), 15000);
		std::string url = std::format("/stockspecs");

		std::string content;
		auto res = cli.Get(url.c_str(), [&](const char* data, size_t data_length) {
			content.assign(data, data_length);
		return true;
			});
		std::stringstream ss;
		ss << content;
		auto rows = get_cvs_rows(ss, '\t');
		for (int i = 1; i < rows.size(); i++) {
			auto& row = rows[i];
			Spec spec;
			spec.id = row[0];
			specs.push_back(spec);
		}
	}
	Spec GetSpecById(const std::string& id) {
		for (auto& s : specs) {
			if (to_upper_copy(s.id) == to_upper_copy(id) || to_upper_copy(id_without_slash(s.id)) == to_upper_copy(id)) {
				return s;
			}
			if ((id.rfind("r_", 0) == 0 || id.rfind("R_", 0) == 0) && (s.id == id.substr(2) || id_without_slash(s.id) == id.substr(2))) {
				return s;
			}
		}
		Spec ret;
		ret.id = id;
		return ret;
		assert(false);
	}
	static StockSpec& instance() {
		static std::mutex smu;
		smu.lock();
		static StockSpec instance_;
		smu.unlock();
		return instance_;
	}
};

bool IsValidIPv4(const std::string& str) {
	const std::regex ipv4_pattern(R"(^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
	return std::regex_match(str, ipv4_pattern);
}
/**
 * @param addr
 *             - ""£º Config::instance().data_provider_addr()
 *             - IP (like "192.168.1.100")
 *             - host name (like "DESKTOP-ABCD")
 */
std::optional<Time> GetServerTime(const std::string& addr = "", int max_retries = 3) {
	std::string final_addr;
	if (addr.empty()) { final_addr = Config::instance().data_provider_addr(); }
	else if (IsValidIPv4(addr)) { final_addr = addr; }
	else {
		final_addr = getIPAddressByHostname(addr);
		if (final_addr.empty()) {
			return std::nullopt;
		}
	}
	int port = Config::instance().data_provider_port();

	httplib::Client cli(final_addr, port);

	cli.set_connection_timeout(2, 0);
	cli.set_read_timeout(3, 0);

	std::string url = "/time";

	for (int attempt = 1; attempt <= max_retries; ++attempt) {
		std::string content;
		auto res = cli.Get(url.c_str(), [&](const char* data, size_t data_length) {
			content.append(data, data_length);
		return true;
			});

		if (res && res->status == 200) {
			try {
				return Time(content);
			}
			catch (const std::exception& e) {
				return std::nullopt;
			}
		}
		else {
			if (attempt < max_retries) {
				std::this_thread::sleep_for(std::chrono::milliseconds(50 * attempt));
			}
		}
	}

	return std::nullopt;
}

std::chrono::system_clock::time_point GetServerCNFUpdatedAt() {
	httplib::Client cli(Config::instance().data_provider_addr(), Config::instance().data_provider_port());
	std::string url = std::format("/cnf/updated_at");

	std::string content;
	auto res = cli.Get(url.c_str(), [&](const char* data, size_t data_length) {
		content.assign(data, data_length);
	return true;
		});
	return yyyy_mm_dd_hh_ss_ms_to_time_point(content);
}

}
