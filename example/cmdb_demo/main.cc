#include <vector>

#include "../../xweb_server/cmdb/cmdb_manager.h"

#include "template/loadManage.h"
#include "common/json_util.h"

using namespace xbrother;

int main(){
	auto cmdb = CmdbManager::getInstance();
	cmdb->Init("cmdb.db");

	/*
	std::vector<int> ids;
	cmdb->newID(35, ids);

	for (int i=0; i< ids.size(); i++){
		cout << ids.at(i) << endl;
	}

	std::vector<S_Resource> rs;

	for (auto id: ids){
		S_Resource r;
		r.id=id;
		r.resource_id="0_";
		r.attributes="{\"name\": \"测试\"}";
		r.version=0;
		r.deleted=0;
		rs.push_back(r);
	}
	*/

	std::vector<S_Device> rs;

	std::vector<S_ID> idPairs;

	auto err = cmdb->newID(1, idPairs);
	if (err != ERROR_NONE){
		return 1;
	}

	JsonObject attr;

	loadManage::setTemplateDir("../../config/drivers", 5);
	auto x = loadManage::load("2.5.14.1.1.1.2");
	baseInfo y = x->getBaseInfo();
	for (auto i: y){
		attr.setValue(i.first, i.second);
	}

	for (auto idPair: idPairs){
		S_Device r;
		r.id = idPair.id;
		r.resource_id = idPair.resource_id;
		r.attributes = attr.toString();
		r.version = 0;
		r.deleted = 0;
		rs.push_back(r);
	}



	cmdb->updateDevices(rs);
	return 0;
}

