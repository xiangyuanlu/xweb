/**
 * @Created by xiwenqiang 2020/3/2
 *
 */


define([
    'i18n!page/linkage_storage/nls/vars'
], function(vars){

    function getConfig() {
        return [
            {
                type: 'selection',
                width: 60,
                align: 'center'
            },
            {
                type: 'index',
                title: vars.serial,
                width: 70,
                align: 'center'
            },
            {
                title: vars.name,
                key: 'name',
                align: 'center',
                width: 200
            },
            {
                title: vars.createTime,
                key: 'create_timestamp',
                align: 'center',
                render: (h, params) => {
                    return h('div', [
                        h('span', { },params.row.create_timestamp ? this.formatDate(params.row.create_timestamp) : '-')
                    ])
                }
            },
            {
                title: vars.lastTime,
                key: 'run_timestamp',
                align: 'center',
                render: (h, params) => {
                    return h('div', [
                        h('span', { }, params.row.run_timestamp ? this.formatDate(params.row.run_timestamp) : '-')
                    ])
                }
            },
            {
                title: vars.runStatus,
                key: 'run_status',
                align: 'center',
                render: (h, params) => {
                    return h('div', [
                        h('span', {
                            style: {
                                color: params.row.enable ? (params.row.run_status != 0 ? 'red':'green') : 'orange'
                            }
                        }, params.row.enable ? (params.row.run_status == 0 ? vars.normal : vars.abnormal) : vars.unuse)
                    ])
                }
            },
            {
                title: vars.errorMsg,
                key: 'error_msg',
                align: 'center',
                render: (h, params) => {
                    return h('div', [
                        h('span', { }, params.row.error_msg ? params.row.error_msg : '-')
                    ])
                }
            },
            {
                title: vars.operation,
                key: 'action',
                align: 'center',
                width: 220,
                /*
                 * 操作按钮显示的逻辑
                 *
                 * enable 为启用状态下  当前策略只能进行  查看 执行 和 进行停用
                 *
                 * enable 为停用状态下 当前策略能进行 编辑 删除 和 进行启用
                 *
                 */
                render: (h, params) => {
                    return h('div', [
                        h('Button', {
                            props: {
                                type: 'text',
                                size: 'small'
                            },
                            style: {
                                marginRight: '5px',
                                color: 'rgb(2, 167, 240)'
                            },
                            on: {
                                click: () => {
                                    this.enableHandle(params.index)
                                }
                            }
                        }, params.row.enable ? vars.unuse : vars.use),
                        h('Button', {
                            props: {
                                type: 'text',
                                size: 'small'
                            },
                            style: {
                                color: 'rgb(2, 167, 240)',
                                display: params.row.enable ? 'inline-block' : 'none'
                            },
                            on: {
                                click: () => {
                                    this.runStorage(params.index)
                                }
                            }
                        }, vars.execute),
                        h('Button', {
                            props: {
                                type: 'text',
                                size: 'small'
                            },
                            style: {
                                marginRight: '5px',
                                color: 'rgb(2, 167, 240)'
                            },
                            on: {
                                click: () => {
                                    this.editHandle(params.index, params.row.enable ? 'check' : 'edit')
                                }
                            }
                        }, params.row.enable ? vars.view : vars.edit),
                        h('Button', {
                            props: {
                                type: 'text',
                                size: 'small'
                            },
                            style: {
                                color: 'rgb(2, 167, 240)',
                                display: params.row.enable ? 'none' : 'inline-block'
                            },
                            on: {
                                click: () => {
                                    this.listRemove(params.index)
                                }
                            }
                        }, vars.remove)
                    ]);
                }
            }
        ]
    }

    return getConfig

});