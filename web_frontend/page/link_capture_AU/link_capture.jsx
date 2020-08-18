require([
    'jquery',
    'i18n!page/link_capture_AU/nls/vars',
    'vue2',
    'alert_dialog',
    'simple_dialog',
    'zTree',
    'iview',
    'iview/locale',
    'zTree-hide',
    'commandTree',
    'cTreeUtil'
], function($, vars, Vue, alertDialog, simpleDialog, zTree, iview, locale, ztreHide,commandTree,cTreeUtil) {

    const START_CAPTURE_URL = '/api/v3/project/device/task'; // 启动抓包 地址  post
    const CAPTURE_CONFIG_URL = '/api/v3/project/device/task'; // 获取抓包配置 get
    const CAPTURE_COMMAND_URL = '/api/v3/project/device/task/command'; // 获取抓包命令 tree get

    const IP_regx = /^(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])\.(\d{1,2}|1\d\d|2[0-4]\d|25[0-5])$/;
    const PORT_regx = /^([0-9]|[1-9]\d|[1-9]\d{2}|[1-9]\d{3}|[1-5]\d{4}|6[0-4]\d{3}|65[0-4]\d{2}|655[0-2]\d|6553[0-5])$/;
    const DURATION_regx = /^[1-9]\d*$/;

    // tree 设置
    const treeSetting = {
        view: {
            nameIsHTML: false
            // showIcon: false,
            // showLine: false
        },
        check: {
            enable: true
        },
        edit: {
            enable: false,
            drag: {
                isCopy: false,
                isMove: false
            }
        },
        data: {
            simpleData: {
                idKey: "id",
                enable: true,
                pIdKey: "pid"
            }
        },
        callback: {
            onCheck: nodeCheckHandle
        }
    };

    // tree 对象
    let tree = null;

    Vue.use(iview, {locale: locale.default});
    let vm = new Vue({
        el: '#app',
        data() {
            return {
                i18n: vars,
                resource_id: '',
                searchCommands: '', // unuse
                selectedCommands: [],
                isValidParam: false,
                pageModel: {
                    ip: '', // string  接收抓包数据端IP
                    port: '', // int 接收抓包数据端端口
                    duration: '',  // 抓包持续时间
                    commands: '', // 抓包的命令
                    status: 0 // 状态；1，启动；0，停止；null，未初始化
                },
                ruleValidate: {
                    ip: [
                        { validator: this.validIP, trigger: 'blur'  }
                    ],
                    port: [
                        { validator: this.validIPort, trigger: 'blur'  }
                    ],
                    duration: [
                        { validator: this.validDuration, trigger: 'blur'  }
                    ]
                },
                treeObj: null,
                commandsTree: null,
                searchConfig: {
                    model: '',
                    loading: false,
                    options: []
                }
            }
        },
        watch: {
            'pageModel': {
                handler: function() {
                    this.isValidParam = this.validParam()
                },
                deep: true
            },
            'selectedCommands': function() {
                this.isValidParam = this.validParam()
            }
        },
        mounted() {
            this.commandsTree = [ { id: 'root', pid: 'parent', name: this.i18n.all, open: true } ];
            this.resource_id = this.getQueryString('resource_id');
            this.initTree();
        },
        methods: {
            // 初始化当前设备抓包参数
            initConfig() {
                this.getCaptureConfig(this.resource_id)
                    .then(response => {
                        // 使用当前  返回值中data 和 commands判断设备初始化有无设置抓包参数
                        if (response.data.ip !== '' && response.data.commands !== '') {
                            this.setPageModel(response.data);
                            this.initCheckNode(response.data.commands);
                        }
                    })
                    .catch(() => {
                        // simpleDialog.error(this.i18n.initParamError)
                    })
            },
            setPageModel(obj) {
                Object.assign(this.pageModel, obj)
            },
            initCheckNode(commands) {
                if (commands) {
                    if (commands.includes(',')) {
                        commands.split(',').forEach(item => {
                            const node = this.treeObj.getNodeByParam('id', item, null );
                            this.treeObj.checkNode(node, true, true);
                            this.selectedCommands.push(node)
                        })
                    } else {
                        const node = this.treeObj.getNodeByParam('id', commands, null );
                        this.treeObj.checkNode(node, true, true);
                        this.treeObj.expandNode(node, true);
                        this.selectedCommands.push(node)
                    }
                }
            },
            getCaptureConfig(resource_id) {
                return new Promise((resolve, reject) => {
                    $.ajax({
                        url: CAPTURE_CONFIG_URL,
                        type: 'GET',
                        data: {resource_id},
                        success: (response) => {
                            resolve(response)
                        },
                        error: () => {
                            reject('error')
                        }
                    })
                })
            },
            onChangeItem(option) {
                this.handleSearch(option)
            },
            remoteMethod(query) {
                if (query !== '') {
                    this.searchConfig.loading = true;
                    setTimeout(() => {
                        this.searchConfig.loading = false;
                        const treeObj = $.fn.zTree.getZTreeObj('tree');
                        const nodes = treeObj.transformToArray(treeObj.getNodes());
                        const list = nodes.map(item => {
                            return {
                                value: item.name,
                                label: item.name
                            };
                        });
                        this.searchConfig.options = list.filter(item => item.label.toLowerCase().indexOf(query.toLowerCase()) > -1);
                    }, 200);
                } else {
                    this.options = [];
                }
            },
            // 获取 上层传递参数
            getQueryString: function getQueryString(key) {
                let reValue = "";
                const search = document.location.search;
                const tmp = search.substr(1).split("&");
                for (let i = 0; i < tmp.length; i++) {
                    const param = tmp[i].split("=");
                    if ((param[0] == key) && (param[1] != "")) {
                        reValue = param[1];
                        break;
                    }
                }
                return reValue;
            },
            // 初始化指令树
            initTree() {
                this.getTestTreeData(this.resource_id)
                    .then(response => {
                        if (response.data && response.data.commands && response.data.commands.length) {
                            this.buildTreeData(response.data.commands);
                            this.treeObj = $.fn.zTree.init($('#tree'), treeSetting, this.commandsTree);
                            tree = this.treeObj;
                            this.initConfig();
                        }
                    })
                    .catch(() => {
                        simpleDialog.error(this.i18n.initCommandTreeError)
                    });
            },
            getTestTreeData(resource_id) {
                return new Promise((resolve, reject) => {
                    $.ajax({
                        url: CAPTURE_COMMAND_URL,
                        type: 'GET',
                        data: {resource_id},
                        success: (response) => {
                            resolve(response)
                        },
                        error: () => {
                            reject('error')
                        }
                    })
                })
            },
            // 构建树数据  simpleData
            buildTreeData(origin) {
                if (Array.isArray(origin)) {
                    origin.forEach((item) => {
                        const node = {id: item.id, pid: 'root', name: item.desc, resource: JSON.parse(JSON.stringify(item))};
                        this.commandsTree.push(node);
                        const spots = item.spots && item.spots.length ? item.spots : [];
                        spots.forEach((spot, i) => {
                            const detail = {id: spot + '__' + i, pid: node.id, name: spot, nocheck: true};
                            this.commandsTree.push(detail);
                        })
                    });
                }
            },
            // 搜索指令
            handleSearch(name) {
                const treeObj = $.fn.zTree.getZTreeObj('tree');
                if (name) {
                    const node = treeObj.getNodeByParam("name", name);
                    treeObj.selectNode(node);
                    if (node.pid != 'root') {
                        const parent = treeObj.getNodeByParam("pid", node.pid);
                        treeObj.expandNode(parent, true)
                    } else {
                        treeObj.expandNode(node, true);
                    }
                }

            },
            // 启动 or 停止
            handleStart() {
                if (!this.isValidParam) {
                    simpleDialog.error(this.i18n.valid);
                    return
                }
                this.selectedCommands = this.treeObj.getCheckedNodes(true);
                const params = {
                    resource_id: this.resource_id,
                    ip: this.pageModel.ip,
                    port: this.pageModel.port,
                    duration: this.pageModel.duration,
                    // 过滤掉 root 根节点不是有效的测点
                    commands: this.selectedCommands.filter(node => { return node.id != 'root' }).map(item => {return item.id}).join(','),
                    status: this.pageModel.status ? 0 : 1  // 如果是启动  对应这个就是去停止 如果停止的那就是去启动
                };
                this.save(params)
                    .then(response => {
                        if (response && response.error_code === '00') {
                            if (!this.pageModel.status) {
                                this.pageModel.status = 1;
                                simpleDialog.success(this.i18n.started)
                            } else  {
                                simpleDialog.success(this.i18n.toStop)
                                this.pageModel.status = 0;
                            }
                        } else {
                            simpleDialog.error(`${this.pageModel.status ? this.i18n.stopError : this.i18n.startError} 
                            ${this.i18n.message} ${response.error_code} ~ ${response.error_msg}`);
                        }
                    })
                    .catch(error => {
                        if (!this.pageModel.status) {
                            simpleDialog.error(this.i18n.startError);
                        } else {
                            simpleDialog.error(this.i18n.stopError);
                        }
                    })
            },
            save(params) {
                return new Promise((resolve, reject) => {
                    $.ajax({
                        url: START_CAPTURE_URL,
                        type: 'POST',
                        data: JSON.stringify(params),
                        success: (response) => { resolve(response) },
                        error: (error) => { reject(error) }
                    })
                })
            },
            validIP(rule, value, callback) {
                if (!value) {
                    return callback(new Error(this.i18n.ipInputEmpty))
                } else if (!IP_regx.test(value)) {
                    callback(new Error(this.i18n.ipInputError))
                } else {
                    callback()
                }
            },
            validIPort(rule, value, callback) {
                if (!value) {
                    return callback(new Error(this.i18n.portInputEmpty))
                }else if (!PORT_regx.test(value)) {
                    callback(new Error(this.i18n.portInputError))
                } else {
                    callback()
                }
            },
            validDuration(rule, value, callback) {
                if (!value) {
                    return callback(new Error(this.i18n.durationEmpty))
                } else if (!DURATION_regx.test(value)) {
                    callback(new Error(this.i18n.durationInputError))
                } else {
                    callback()
                }
            },
            validParam() {
                const ipValid = this.pageModel.ip && IP_regx.test(this.pageModel.ip);
                const portValid = this.pageModel.port && PORT_regx.test(this.pageModel.port);
                const durationValid = this.pageModel.duration && DURATION_regx.test(this.pageModel.duration);
                const commandsValid = this.selectedCommands.length != 0;
                return ipValid && portValid && durationValid && commandsValid
            }
        }
    });

    function nodeCheckHandle(event, treeId, treeNode) {
        if (treeNode.checked) {
            vm.$data.selectedCommands.push(treeNode)
        } else {
            const index = vm.$data.selectedCommands.findIndex((item) => {
                return item.id === treeNode.id
            });
            vm.$data.selectedCommands.splice(index, 1);
        }
    }

});