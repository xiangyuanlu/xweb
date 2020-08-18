'use strict';

function _defineProperty(obj, key, value) {
    if (key in obj) {
        Object.defineProperty(obj, key, {value: value, enumerable: true, configurable: true, writable: true});
    } else {
        obj[key] = value;
    }
    return obj;
}
;
(function (f) {
    // CommonJS
    if (typeof exports === "object" && typeof module !== "undefined") {
        module.exports = f(require('react'), require('react-dom'), require('underscore'), require('js/component/table/checkbox'), require('css!js/component/table/table.css'), require('i18n!js/component/table/nls/vars'), require('theme'));

        // RequireJS
    } else if (typeof define === "function" && define.amd) {
        define(['react', 'react-dom', 'underscore', 'js/component/table/checkbox', 'css!js/component/table/table.css', 'i18n!js/component/table/nls/vars', 'theme'], f);
    } else {
        var g;
        if (typeof window !== "undefined") {
            g = window;
        } else if (typeof global !== "undefined") {
            g = global;
        } else if (typeof self !== "undefined") {
            g = self;
        } else {
            g = this;
        }
        g.table = f(g.React, g.React.__SECRET_DOM_DO_NOT_USE_OR_YOU_WILL_BE_FIRED, g.m, g.Checkbox, g.css, g.vars, g.theme, {});
    }
})(function (React, ReactDOM, _, Checkbox, css, vars, theme) {
    var PropTypes = React.PropTypes;
    var _React$addons = React.addons;
    var update = _React$addons.update;
    var PureRenderMixin = _React$addons.PureRenderMixin;

    var ORDER = {
        title: vars.No,
        width: '40px',
        render: function render(text, index, record) {
            return this.startIndex + index;
        }
    };

    var CHECKBOX = {
        title: function title() {
            var _state = this.state;
            var selectedRows = _state.selectedRows;
            var dataSource = _state.dataSource;
            var checkedCount = 0;
            var _iteratorNormalCompletion = true;
            var _didIteratorError = false;
            var _iteratorError = undefined;

            try {
                for (var _iterator = Object.keys(dataSource)[Symbol.iterator](), _step; !(_iteratorNormalCompletion = (_step = _iterator.next()).done); _iteratorNormalCompletion = true) {
                    var i = _step.value;

                    if (dataSource[i].checked) {
                        checkedCount++;
                    }
                }
            } catch (err) {
                _didIteratorError = true;
                _iteratorError = err;
            } finally {
                try {
                    if (!_iteratorNormalCompletion && _iterator['return']) {
                        _iterator['return']();
                    }
                } finally {
                    if (_didIteratorError) {
                        throw _iteratorError;
                    }
                }
            }

            var allChecked = checkedCount === dataSource.length && !!dataSource.length;
            return React.createElement(Checkbox, {checked: allChecked, onChange: this.handleSelectAll});
        },
        width: '40px',
        unescape: true,
        dataIndex: 'checked',
        render: function render(text, index, record) {
            return React.createElement(Checkbox, {
                checked: text || false,
                onChange: this.handleSelectRow.bind(this, index, record)
            });
        }
    };

    var Component = React.createClass({
        displayName: 'Table',
        propTypes: {
            order: PropTypes.object,
            rowSelection: PropTypes.object,
            columns: PropTypes.arrayOf(PropTypes.object),
            dataSource: PropTypes.arrayOf(PropTypes.object),
            noDataText: PropTypes.string
        },
        getDefaultProps: function getDefaultProps() {
            return {
                //order: {startIndex: 1},
                /*rowSelection: {
                 type: 'checkbox',
                 onChange: _.noop(),
                 onSelect: _.noop(),
                 onSelectAll: _.noop
                 },*/
                rowClick: function rowClick() {
                },
                columns: [],
                dataSource: []
            };
        },
        getInitialState: function getInitialState() {
            var _props = this.props;
            var dataSource = _props.dataSource;
            var columns = _props.columns;
            var order = _props.order;
            var rowSelection = _props.rowSelection;
            var noDataText = _props.noDataText;
            var newDS = columns.concat([]);

            if (_ && !_.isEmpty(order)) {
                newDS = update(newDS, {$unshift: [ORDER]});
                this.startIndex = order.startIndex || 1;
            }
            if (_ && !_.isEmpty(rowSelection)) {
                this.rowSelection = update({
                    type: 'checkbox',
                    onChange: _.noop,
                    onSelect: _.noop,
                    onSelectAll: _.noop
                }, {
                    $merge: rowSelection
                });
                newDS = update(newDS, {$unshift: [CHECKBOX]});
            }

            return {
                columns: newDS,
                dataSource: this.initDataSource(dataSource),
                selectedRows: [],
                noDataText: noDataText
            };
        },
        initDataSource: function initDataSource(datas) {
            var checked = arguments.length <= 1 || arguments[1] === undefined ? false : arguments[1];

            return datas.map(function (val) {
                return update(val, {$merge: {checked: checked}});
            });
        },
        renderColgroup: function renderColgroup() {
            return this.state.columns.map(function (th, i) {
                return React.createElement('col', {key: i, width: th.width});
            });
        },
        renderThs: function renderThs() {
            var _this = this;

            return this.state.columns.map(function (th, i) {
                if (th.titleHTML) {
                    var html = {__html: th.titleHTML};
                    return React.createElement('th', {key: i, width: th.width, dangerouslySetInnerHTML: html});
                } else {
                    return React.createElement(
                        'th',
                        {key: i, width: th.width},
                        typeof th.title === 'function' ? th.title.call(_this) : th.title
                    );
                }
            });
        },
        renderTrs: function renderTrs() {
            var _this2 = this;

            var rowClick = this.props.rowClick;
            if (this.state.dataSource.length == 0 && this.state.noDataText) {
                return React.createElement(
                    'tr',
                    null,
                    React.createElement(
                        'td',
                        {
                            colSpan: this.state.columns.length,
                            className: 'nodata'
                        },
                        this.state.noDataText
                    )
                );
            } else {
                return this.state.dataSource.map(function (td, i) {
                    return React.createElement(
                        'tr',
                        {key: i, onClick: rowClick.bind(_this2, td, i)},
                        _this2.renderTds(td, i)
                    );
                });
            }
        },
        renderTds: function renderTds(td, index) {
            var _this3 = this;

            return this.state.columns.map(function (th, i) {
                var clickFn = th.clickFn ? th.clickFn.bind(_this3, td[th.dataIndex], index, td) : null,
                    html = _this3.setInnerHtml(td, index, th);
                if (th.unescape) {
                    return React.createElement(
                        'td',
                        {
                            key: i,
                            className: th.className ? th.className : null,
                            style: th.style ? th.style : null,
                            onClick: clickFn
                        },
                        html
                    );
                }
                var hasTag = (html.__html + '').match(/<[^>]*>/);
                return React.createElement('td', {
                    key: i,
                    className: th['class'] ? th['class'] : null,
                    style: th.style ? th.style : null,
                    onClick: clickFn,
                    title: hasTag ? null : html.__html,
                    dangerouslySetInnerHTML: html
                });
            });
        },
        setInnerHtml: function setInnerHtml(td, index, th) {
            var result = th.render ? th.render.apply(this, [td[th.dataIndex], index, td]) : td[th.dataIndex];
            return th.unescape ? result : {__html: result};
        },
        updateAllData: function updateAllData(order, dataSource) {
            this.startIndex = 1;
            if (order && order.startIndex) {
                this.startIndex = order.startIndex;
            }
            this.setState({
                dataSource: dataSource,
                selectedRows: []
            });
        },
        addRowData: function addRowData(rows) {
            var data = _.isArray(rows) ? rows : [rows];
            this.setState({
                dataSource: update(this.state.dataSource, {
                    $push: data
                })
            });
        },
        updateRowData: function updateRowData(data) {
            var dataSource = this.state.dataSource;
            for (var key in data) {
                dataSource = update(dataSource, _defineProperty({}, key, {
                    $merge: data[key]
                }));
            }
            this.setState({dataSource: dataSource});
        },
        removeRowData: function removeRowData(indexes) {
            var dataSource = this.state.dataSource,
                selectedRows = this.state.selectedRows;
            indexes.forEach((function (index) {
                index = Number(index);
                var checkIndex = _.indexOf(selectedRows, index);
                if (checkIndex > -1) {
                    selectedRows = update(selectedRows, {
                        $splice: [[checkIndex, 1]]
                    });
                }
                dataSource = update(dataSource, _defineProperty({}, index, {$set: null}));
            }).bind(this));

            this.setState({
                selectedRows: selectedRows,
                dataSource: _.reject(dataSource, function (item) {
                    return item === null;
                })
            });
        },
        render: function render() {
            var colgroup = this.renderColgroup();
            return React.createElement(
                'div',
                {className: 'c-table'},
                React.createElement(
                    'div',
                    {className: 'c-table__thead'},
                    React.createElement(
                        'table',
                        null,
                        React.createElement(
                            'colgroup',
                            null,
                            colgroup
                        ),
                        React.createElement(
                            'thead',
                            null,
                            React.createElement(
                                'tr',
                                null,
                                this.renderThs()
                            )
                        )
                    )
                ),
                React.createElement(
                    'div',
                    {className: 'c-table__tbody'},
                    React.createElement(
                        'table',
                        null,
                        React.createElement(
                            'colgroup',
                            null,
                            colgroup
                        ),
                        React.createElement(
                            'tbody',
                            null,
                            this.renderTrs()
                        )
                    )
                )
            );
        },
        handleSelectAll: function handleSelectAll(checked) {
            var _state2 = this.state;
            var selectedRows = _state2.selectedRows;
            var dataSource = _state2.dataSource;
            var newSelectedRows = [];
            var changeRows = [];

            if (checked) {
                _.each(dataSource, function (data, i) {
                    newSelectedRows[i] = i;
                    if (data.checked !== checked) changeRows.push(i);
                });
            }

            var selectedDatas = _.map(newSelectedRows, function (row) {
                return dataSource[row];
            });
            this.rowSelection.onSelectAll(checked, selectedDatas, changeRows, newSelectedRows);
            this.rowSelection.onChange(newSelectedRows, selectedDatas);

            this.setState({
                selectedRows: newSelectedRows,
                dataSource: this.initDataSource(this.state.dataSource, checked)
            });
        },
        handleSelectRow: function handleSelectRow(index, td, checked) {
            var newSelectedRows = undefined;
            var _state3 = this.state;
            var dataSource = _state3.dataSource;
            var selectedRows = _state3.selectedRows;
            var rowIndex = _.indexOf(selectedRows, index);

            if (rowIndex > -1) {
                newSelectedRows = update(selectedRows, {$splice: [[rowIndex, 1]]});
            } else {
                newSelectedRows = update(selectedRows, {$push: [index]});
            }
            var selectedDatas = _.map(newSelectedRows, function (row) {
                return dataSource[row];
            });
            this.rowSelection.onSelect(td, checked, selectedDatas, index);
            this.rowSelection.onChange(newSelectedRows, selectedDatas, index);

            this.setState({
                dataSource: update(dataSource, _defineProperty({}, index, {$merge: {checked: checked}})),
                selectedRows: newSelectedRows
            });
        }
    });
    return function (el, option) {
        var columns = option.columns;
        var dataSource = option.dataSource;
        var order = option.order;
        var rowSelection = option.rowSelection;
        var noDataText = option.noDataText;

        var instance = ReactDOM.render(React.createElement(Component, {
            order: order,
            rowSelection: rowSelection,
            columns: columns,
            dataSource: dataSource,
            noDataText: noDataText
        }), el);
        return {
            getDOMNode: function getDOMNode() {
                return ReactDOM.findDOMNode(instance);
            },
            getComponentData: function getComponentData() {
                return instance.state.dataSource.concat([]);
            },
            getSelectedRows: function getSelectedRows() {
                return instance.state.selectedRows;
            },
            update: function update() {
                var _ref = arguments.length <= 0 || arguments[0] === undefined ? {
                    order: {startIndex: 1},
                    dataSource: []
                } : arguments[0];

                var order = _ref.order;
                var dataSource = _ref.dataSource;

                instance.updateAllData(order, dataSource);
            },
            addRowData: function addRowData(rows) {
                instance.addRowData(rows);
            },
            updateRowData: function updateRowData(data) {
                instance.updateRowData(data);
            },
            removeRowData: function removeRowData(indexes) {
                instance.removeRowData(indexes);
            },
            getSelectedDatas: function getSelectedDatas() {
                var dataSource = instance.state.dataSource;

                var result = [];
                var _iteratorNormalCompletion2 = true;
                var _didIteratorError2 = false;
                var _iteratorError2 = undefined;

                try {
                    for (var _iterator2 = Object.keys(dataSource)[Symbol.iterator](), _step2; !(_iteratorNormalCompletion2 = (_step2 = _iterator2.next()).done); _iteratorNormalCompletion2 = true) {
                        var i = _step2.value;

                        if (dataSource[i].checked) {
                            result.push(dataSource[i]);
                        }
                    }
                } catch (err) {
                    _didIteratorError2 = true;
                    _iteratorError2 = err;
                } finally {
                    try {
                        if (!_iteratorNormalCompletion2 && _iterator2['return']) {
                            _iterator2['return']();
                        }
                    } finally {
                        if (_didIteratorError2) {
                            throw _iteratorError2;
                        }
                    }
                }

                return result;
            },
            getDataSource: function getDataSource() {
                var dataSource = instance.state.dataSource;

                return dataSource;
            }
        };
    };
})
