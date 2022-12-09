#include "parse.h"
#include <iostream>
#include "common/log.h"

using namespace std;

namespace  xbrother
{
    bool xlsxParse::parseBaseInfo(baseInfo &info) {
        auto sheet = xlsx.getSheet("设备信息表");
        if (sheet) {
            auto body = sheet->getDimension();
            for (int r = body.firstRow; r <= body.lastRow; r++) {
                string key;
                for (int c = body.firstCol; c <= body.lastCol; c++) {
                    auto cell = sheet->getCell(r, c);
                    if (c == 2 && cell) {
                        key = cell->value;
                    }
                    if (c == 3) {
                        if (cell) {
                            info[key] = cell->value;
                        } else {
                            info[key] = "";
                        }
                    }
                }
            }
            return true;
        }
        Errorf("get baseinfo fail");
        return false;
    }

    bool xlsxParse::parseReadSpot(Spots &sp, Header &r) {
	bool load_f = false;
	auto sheet = xlsx.getSheet("测点表_读");
        if (sheet) {
            auto d = sheet->getDimension();
            if (!rHeaderMappIndex(r)) {
                return false;
            }
            for (int r = d.firstRow; r <= d.lastRow; r++) {
                //跳过标题行
                if (r == 1) {
                    continue;
                }
                const auto cell = sheet->getCell(r, 1);
                if (cell && cell->value != "") {
                    Spot p;
                    int i=0;
                    for (int c = d.firstCol; c <= d.lastCol; c++) {
                        const auto cell = sheet->getCell(r, c);
                        if (cell) {
                            p.appendProperty(cell->value);
                        } else {
                            string v("");
                            p.appendProperty(v);
                        }
                    }
                    sp.push_back(std::move(p));
                }
            }
	    load_f = true;
        }

        auto sheet_soe = xlsx.getSheet("测点表_读-SOE");
        if (sheet_soe) {
            auto d = sheet_soe->getDimension();
            if (!rHeaderMappIndex(r)) {
                return false;
            }
            for (int r = d.firstRow; r <= d.lastRow; r++) {
                //跳过标题行
                if (r == 1) {
                    continue;
                }
                const auto cell = sheet_soe->getCell(r, 1);
                if (cell && cell->value != "") {
                    Spot p;
                    int i=0;
                    for (int c = d.firstCol; c <= d.lastCol; c++) {
                        const auto cell = sheet_soe->getCell(r, c);
                        if (cell) {
                            p.appendProperty(cell->value);
                        } else {
                            string v("");
                            p.appendProperty(v);
                        }
                    }
                    sp.push_back(std::move(p));
                }
            }
            load_f =  true;
        }
	if(false == load_f){
		Errorf("get rSpot info fail");
	}
        return load_f;
    }

    bool xlsxParse::parseWriteSport(Spots &sp, Header &w) {
        auto sheet = xlsx.getSheet("测点表_写");
        if (sheet) {
            auto d = sheet->getDimension();
            if (!wHeaderMappIndex(w)) {
                return false;
            }
            for (int r = d.firstRow; r <= d.lastRow; r++) {
                //跳过标题行
                if (r == 1) {
                    continue;
                }
                const auto cell = sheet->getCell(r, 1);
                if (cell && cell->value != "") {
                    Spot p;
                    for (int c = d.firstCol; c <= d.lastCol; c++) {
                        const auto cell = sheet->getCell(r, c);
                        if (cell) {
                            p.appendProperty(cell->value);
                        } else {
                            string v("");
                            p.appendProperty(v);
                        }
                    }
                    sp.push_back(std::move(p));
                }
            }
            return true;
        }
        Errorf("%s: get wSpot info fail", __FUNCTION__);
        return false;
    }

    bool xlsxParse::rHeaderMappIndex(Header &r) {
        auto sheet = xlsx.getSheet("测点表_读");
        if (sheet) {
            auto body = sheet->getDimension();
            for (int c = body.firstCol; c <= body.lastCol; c++) {
                const auto cell = sheet->getCell(1, c);
                if (cell) {
                    r[cell->value] = c-1;
                }
            }
            return true;
        }
        Errorf("get rheader mapp index fail");
        return false;
    }

    bool xlsxParse::wHeaderMappIndex(Header &r){
        auto sheet = xlsx.getSheet("测点表_写");
        if (sheet) {
            auto body = sheet->getDimension();
            for (int c = body.firstCol; c <= body.lastCol; c++) {
                const auto cell = sheet->getCell(1, c);
                if (cell) {
                    r[cell->value] = c-1;
                }
            }
            return true;
        }
        Errorf("get wheader mapp index fail");
        return false;
    }

    bool xlsxParse::parseCommand(commands &commd) {
        const auto sheet = xlsx.getSheet("命令表");
        if (sheet) {
            auto d = sheet->getDimension();
            for (int r = d.firstRow; r <= d.lastRow; r++) {
                //跳过标题行
                if (r == 1) {
                    continue;
                }
                vector<string> sp;
                const auto cell = sheet->getCell(r, 1);
                if (cell) {
                    for (int c = d.firstCol; c <= d.lastCol; c++) {
                        const auto cell = sheet->getCell(r, c);
                        if (cell) {
                            sp.push_back(cell->value);
                        } else {
                            sp.push_back("");
                        }
                    }
                    commd.push_back(sp);
                }
            }
            return true;
        }
        Errorf("get command info fail");
        return false;
    }

    bool xlsxParse::valiSheetName(const std::vector<std::string> &sheetNames) {
        auto& ls = xlsx.sheets();
        if (ls.size() < sheetNames.size()) {
            Errorf("validate sheet name fail sheetnames");
            return false;
        }
        for (const auto &n : sheetNames) {
            bool find = false;
            for (auto &s : ls) {
                if (s.getName() == n) {
                    find = true;
                    break;
                }
            }
            if (!find) {
                Errorf("valisheetName fail sheetname:%s",n.c_str());
                return false;
            }
        }
        return true;
    }
    bool xlsxParse::valiSheetSize(int sheetSize) {
        const auto& ls = xlsx.sheets();
        if (ls.size()>=sheetSize) {
            return true;
        }
        return false;
    }
} // namespace xboard
