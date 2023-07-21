const setParams = (item, alpKeys, tlpKeys, columnEnums, tlpConfigType) => {
  let params = [];
  if (item?.alpConfig) {
    let alpConfig = JSON.parse(item.alpConfig.payload);
    for (const [key, value] of Object.entries(alpConfig)) {
      const arr = alpKeys.find(v => v.prop === key);
      if (arr) {
        let param = '';
        const enums = columnEnums[key];
        if (enums) {
          const enumsName = enums.find(v => v.value === alpConfig[key])?.label;
          param = `${arr?.title || key}=${enumsName || value}`;
        } else {
          param = `${arr?.title || key}=${alpConfig?.[key] || value}`;
        }
        params.push(param);
      }
    }
  }
  if (item?.tlpConfig) {
    let tlpConfig = JSON.parse(item.tlpConfig.payload);
    for (const [key, value] of Object.entries(tlpConfig)) {
      if (tlpKeys?.[tlpConfigType]?.length) {
        const arr = tlpKeys[tlpConfigType].find(v => v.prop === key);
        if (arr && arr.prop !== 'transfer') {
          let param = '';
          const enums = columnEnums[key];
          if (enums) {
            const enumsName = enums.find(v => v.value === tlpConfig[key])?.label;
            param = `${arr?.title || key}=${enumsName || value}`;
          } else {
            param = `${arr?.title || key}=${tlpConfig?.[key] || value}`;
          }
          params.push(param);
        }
      } else {
        if (key !== 'transfer') params.push(`${key}=${value}`);
      }
    }
  }
  return params.join(';');
};

const setLevel = ({ children, templateInfosMap }, callback) => {
  let linkInfoData = {};
  const workerStart = +new Date();
  children.forEach(item => {
    const servedBy = item.servedBy;
    const payload = servedBy.tlpConfig?.payload;
    if (payload && payload !== '{}') {
      const tlpConfig = JSON.parse(servedBy.tlpConfig.payload);
      const tlpConfigType = servedBy.tlpConfig.type;
      const templateName = servedBy?.alpConfig?.type;
      let obj = null;
      if (templateName) {
        obj = templateInfosMap[templateName]?._tlpConfig?.find(v => v.value === tlpConfigType);
      }
      if (Object.keys(tlpConfig)?.length === 1) {
        linkInfoData[obj?.label || tlpConfigType] = {
          name: obj?.label || tlpConfigType,
          pname: 'root',
          fullname: obj?.label || tlpConfigType,
          type: obj?.label || tlpConfigType,
          location: `root/${obj?.label || tlpConfigType}`,
        };
        linkInfoData[servedBy.name] = {
          name: servedBy.name,
          displayName: servedBy.displayName,
          fullname: servedBy.name + ':' + servedBy.displayName,
          quality: servedBy?.quality || servedBy.state === 1 ? 0 : '-',
          state: servedBy.state,
          pname: obj?.label || tlpConfigType,
          params: `协议类型=${templateName}`,
          capabilityTemplate: servedBy.templateName,
          type: 'device',
          location: `root/${obj?.label || tlpConfigType}/${servedBy.name}`,
          str: servedBy.name + servedBy.displayName + '',
          id: item.twin.id,
        };
      } else {
        for (let key in tlpConfig) {
          if (key === 'transfer') {
            linkInfoData[obj?.label || tlpConfigType] = {
              name: obj?.label || tlpConfigType,
              pname: 'root',
              fullname: obj?.label || tlpConfigType,
              type: obj?.label || tlpConfigType,
              location: `root/${obj?.label || tlpConfigType}`,
            };
          } else if (key === 'com') {
            let _obj = null;
            if (templateName) {
              _obj = templateInfosMap[templateName]?._tlpConfig?.find(
                v => v.value === tlpConfigType
              );
            }
            const comName = templateInfosMap[templateName]?._columnEnums?.com?.find(
              v => v.value === tlpConfig['com']
            )?.label;
            linkInfoData[tlpConfig['com']] = {
              name: tlpConfig['com'],
              pname: _obj?.label || tlpConfigType,
              fullname: comName || tlpConfig['com'],
              type: 'com',
              location: `root/${obj?.label || tlpConfigType}/${tlpConfig['com']}`,
            };
            const param = setParams(
              servedBy,
              templateInfosMap[templateName]?._alpKeys,
              templateInfosMap[templateName]?._tlpKeys,
              templateInfosMap[templateName]?._columnEnums,
              tlpConfigType
            );
            linkInfoData[servedBy.name] = {
              name: servedBy.name,
              displayName: servedBy.displayName,
              fullname: servedBy.name + ':' + servedBy.displayName,
              quality: servedBy?.quality || servedBy.state === 1 ? 0 : '-',
              state: servedBy.state,
              pname: tlpConfig['com'],
              params: param,
              capabilityTemplate: servedBy.templateName,
              type: 'device',
              location: `root/${_obj?.label || tlpConfigType}/${tlpConfig['com']}/${servedBy.name}`,
              str: servedBy.name + servedBy.displayName + param,
              id: item.twin.id,
            };
          } else if (key === 'ip') {
            let _obj = null;
            if (templateName) {
              _obj = templateInfosMap[templateName]?._tlpConfig.find(
                v => v.value === tlpConfigType
              );
            }
            const ipName = `${tlpConfig['ip']}:${tlpConfig['port']}`;
            const ipRealName = `${tlpConfigType}-${ipName}`;
            linkInfoData[ipRealName] = {
              name: ipRealName,
              pname: _obj?.label || tlpConfigType,
              fullname: ipName,
              type: 'ip',
              location: `root/${_obj?.label || tlpConfigType}/${ipRealName}`,
            };
            const param = setParams(
              servedBy,
              templateInfosMap[templateName]?._alpKeys,
              templateInfosMap[templateName]?._tlpKeys,
              templateInfosMap[templateName]?._columnEnums,
              tlpConfigType
            );
            linkInfoData[servedBy.name] = {
              name: servedBy.name,
              displayName: servedBy.displayName,
              fullname: servedBy.name + ':' + servedBy.displayName,
              state: servedBy.state,
              quality: servedBy?.quality || servedBy.state === 1 ? 0 : '-',
              pname: ipRealName,
              params: param,
              capabilityTemplate: servedBy.templateName,
              location: `root/${_obj?.label || tlpConfigType}/${ipRealName}/${servedBy.name}`,
              str: servedBy.name + servedBy.displayName + param,
              type: 'device',
              id: item.twin.id,
            };
          }
        }
      }
    }
  });
  const workerEnd = +new Date();
  const time = workerEnd - workerStart;
  callback && callback({ linkInfoData, time });
};

const startMission = payload => {
  setLevel(payload, res => {
    self.postMessage(res);
  });
};

const reStart = payload => {
  startMission(payload);
};

const closeWorker = () => {
  self.close();
};

self.addEventListener('message', e => {
  if (e.data.action === 'start') {
    startMission(e.data.param);
  }
  if (e.data.action === 'reStart') {
    reStart(e.data.param);
  }
  if (e.data.action === 'terminate') {
    closeWorker();
  }
});
