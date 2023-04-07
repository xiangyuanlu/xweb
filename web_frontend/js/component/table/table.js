/**
 *Created by xiaozui on 2016/4/27
 */
'use strict';

function _defineProperty(obj, key, value) { if (key in obj) { Object.defineProperty(obj, key, { value: value, enumerable: true, configurable: true, writable: true }); } else { obj[key] = value; } return obj; }

define(['react', 'react-dom', 'underscore', 'js/component/table/checkbox', 'css!js/component/table/table.css', 'i18n!js/component/table/nls/vars', 'theme'], function (React, ReactDOM, _, Checkbox, css, vars, theme) {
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
            var checkedCount = 0;var _iteratorNormalCompletion = true;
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
            return React.createElement(Checkbox, { checked: allChecked, onChange: this.handleSelectAll });
        },
        width: '40px',
        unescape: true,
        dataIndex: 'checked',
        render: function render(text, index, record) {
            return React.createElement(Checkbox, { checked: text || false,
                onChange: this.handleSelectRow.bind(this, index, record) });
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
                rowClick: function rowClick() {},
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

            if (!_.isEmpty(order)) {
                newDS = update(newDS, { $unshift: [ORDER] });
                this.startIndex = order.startIndex || 1;
            }
            if (!_.isEmpty(rowSelection)) {
                this.rowSelection = update({
                    type: 'checkbox',
                    onChange: _.noop,
                    onSelect: _.noop,
                    onSelectAll: _.noop
                }, {
                    $merge: rowSelection
                });
                newDS = update(newDS, { $unshift: [CHECKBOX] });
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
                return update(val, { $merge: { checked: checked } });
            });
        },
        renderColgroup: function renderColgroup() {
            return this.state.columns.map(function (th, i) {
                return React.createElement('col', { key: i, width: th.width });
            });
        },
        renderThs: function renderThs() {
            var _this = this;

            return this.state.columns.map(function (th, i) {
                if (th.titleHTML) {
                    var html = { __html: th.titleHTML };
                    return React.createElement('th', { key: i, width: th.width, dangerouslySetInnerHTML: html });
                } else {
                    return React.createElement(
                        'th',
                        { key: i, width: th.width },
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
                        { colSpan: this.state.columns.length,
                            className: 'nodata' },
                        this.state.noDataText
                    )
                );
            } else {
                return this.state.dataSource.map(function (td, i) {
                    return React.createElement(
                        'tr',
                        { key: i, onClick: rowClick.bind(_this2, td, i) },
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
                        { key: i,
                            className: th.className ? th.className : null,
                            style: th.style ? th.style : null,
                            onClick: clickFn },
                        html
                    );
                }
                var hasTag = (html.__html + '').match(/<[^>]*>/);
                return React.createElement('td', { key: i,
                    className: th['class'] ? th['class'] : null,
                    style: th.style ? th.style : null,
                    onClick: clickFn,
                    title: hasTag ? null : html.__html,
                    dangerouslySetInnerHTML: html });
            });
        },
        setInnerHtml: function setInnerHtml(td, index, th) {
            var result = th.render ? th.render.apply(this, [td[th.dataIndex], index, td]) : td[th.dataIndex];
            return th.unescape ? result : { __html: result };
        },
        updateAllData: function updateAllData(order, dataSource) {
            this.startIndex = _.isEmpty(order) ? 1 : order.startIndex;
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
            this.setState({ dataSource: dataSource });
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
                dataSource = update(dataSource, _defineProperty({}, index, { $set: null }));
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
                { className: 'c-table' },
                React.createElement(
                    'div',
                    { className: 'c-table__thead' },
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
                    { className: 'c-table__tbody' },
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
                newSelectedRows = update(selectedRows, { $splice: [[rowIndex, 1]] });
            } else {
                newSelectedRows = update(selectedRows, { $push: [index] });
            }
            var selectedDatas = _.map(newSelectedRows, function (row) {
                return dataSource[row];
            });
            this.rowSelection.onSelect(td, checked, selectedDatas, index);
            this.rowSelection.onChange(newSelectedRows, selectedDatas, index);

            this.setState({
                dataSource: update(dataSource, _defineProperty({}, index, { $merge: { checked: checked } })),
                selectedRows: newSelectedRows
            });
        }
    });

    // TODO  封装到table组件里去，支持最大列宽，可配置拖拽
    function colResize() {
        var resizable = false; //当时是否可拖动
        var minWidth = 20;  //每列的最小宽度
        var resizeHeader;   //当前拖动的列
        var resizeCol;
        var resizeCol1;
        var leftLine;       //左参考线
        var rightLine;      //右参考线
        var resizing;
        $(function(){
            //监听标题行的mouosemove事件
            $(".c-table .c-table__thead table th").unbind("mousemove");
            $(".c-table .c-table__thead table th").mousemove(function(e){
                var target = $(e.target);
                if(resizing){
                    //当已经在拖动变化列宽时
                    onDraging(e);
                }else if(fnIsLeftEdge(e)){
                    //靠近左边框时，将当前的处理header
                    //设置为左边的一个，这样就相当于是拖动列
                    //的右边框，可以只计算该header的右边框参
                    //考线的移动,方便处理
                    resizeHeader = target.prev();
                    const tableElList = target.parents(".c-table");
                    if(tableElList.size() === 0) return;
                    const colscolgroups = tableElList[0].querySelectorAll("colgroup");
                    const  [headGroup, bodyGroup] = colscolgroups;
                    resizeCol =  $(headGroup).find("col").eq(resizeHeader.prevAll().length);
                    resizeCol1 = $(bodyGroup).find("col").eq(resizeHeader.prevAll().length);
                    //不响应第一列的左边框拖动事件
                    if(resizeHeader.length == 0)
                        return;
                    //当鼠标停在左边框时，设置当前为可拖动状态
                    resizable = true;
                    //设置鼠标样式为拖动时的样式
                    target.css("cursor", "ew-resize");
                }else if(fnIsRightEdge(e)){
                    //当鼠标停留在右边框时
                    resizeHeader = target;
                    const tableElList = target.parents(".c-table");
                    if(tableElList.size() === 0) return;
                    const colscolgroups = tableElList[0].querySelectorAll("colgroup");
                    const  [headGroup, bodyGroup] = colscolgroups;
                    resizeCol =  $(headGroup).find("col").eq(resizeHeader.prevAll().length);
                    resizeCol1 = $(bodyGroup).find("col").eq(resizeHeader.prevAll().length);
                    // resizeCol = $(".c-table .c-table__thead table colgroup col").eq(resizeHeader.prevAll().length);
                    // resizeCol1 = $(".c-table .c-table__tbody table colgroup col").eq(resizeHeader.prevAll().length);
                    resizable = true;
                    target.css("cursor", "ew-resize");
                }else{
                    //超出可拖动的区域，设为不可拖动状态
                    resizable = false;
                    target.css("cursor", "default");
                }
            });
            //当在拖动列上点击鼠标
            $(".c-table .c-table__thead table th").unbind("mousedown");
            $(".c-table .c-table__thead table th").mousedown(function(e){
                onDragingStart(e);
                //当在document上移动鼠标,因为拖动可能超出表格的范围
                $(document).mousemove(function(e){
                    onDraging(e);
                });
                //当拖动而释放时候未在标题行的释放也需要结束拖动
                $(document).mouseup(function(e){
                    onDragingEnd(e);
                });
                // 鼠标离开当前iframe
                $(document).mouseleave(function(e){
                    onDragingEnd(e);
                });
            });
        });
        /**
         * 计算当前鼠标位置是不是在可拖动的范围内
         * @param event e目标事件
         * @side boolean true表示在左边边框附近，false表示右边
         * @return boolean true在表格边框附近，false未在
         */
        function _fnIsColEdge(e, side){
            var target = $(e.target);
            var x = e.pageX;
            var offset = target.offset();
            var left = offset.left;
            var right = left + target.outerWidth();
            return side ? x<=left+2 : x >=right-2;
        }
        /**
         * 计算当前鼠标位置是不是在左边框附近
         * @param event e目标事件
         * @return boolean true是， false否
         */
        function fnIsLeftEdge(e){
            return _fnIsColEdge(e, true);
        }
        /**
         * 计算当前鼠标位置是不是在右边框附近
         * @param event e目标事件
         * @return boolean true是， false否
         */
        function fnIsRightEdge(e){
            return _fnIsColEdge(e, false);
        }
        /**
         * 初始化拖动状态
         * @param event e目标事件
         * @return void
         */
        function onDragingStart(e){
            //当前是否为拖动状态
            if(resizable){
                //设置当前文本不可选中，否则拖动时会选中文本
                $("body").css("user-select", "none");
                //创建参考线
                if(!leftLine){
                    leftLine = $("<div></div>");
                    leftLine.addClass("resize_line");
                    leftLine.appendTo("body");
                    rightLine = leftLine.clone();
                    rightLine.appendTo("body");
                }
                //显示参考线
                leftLine.css({"top":resizeHeader.offset().top, "left": resizeHeader.offset().left, "height": $(".c-table").innerHeight()});
                rightLine.css({"top":resizeHeader.offset().top, "left": e.pageX, "css":"col-resize", "height": $(".c-table").innerHeight()});
                leftLine.show();
                rightLine.show();
                //设置为已经在拖动
                resizing = true;
            }
        }
        /**
         * 列宽拖动中
         * @param event e目标事件
         * @return void
         */
        function onDraging(e){
            //如果已经在拖动
            if(resizing){
                //拖动后的列宽不能小于最小列宽
                if(e.pageX - resizeHeader.offset().left > minWidth){
                    rightLine.css("left", e.pageX);
                }
            }
        }
        /**
         * 鼠标释放拖动结束，改变列宽，结束拖动状态
         * @param event e目标事件
         * @return void
         */
        function onDragingEnd(e){
            $(document).unbind("mousemove");
            $(document).unbind("mouseup");
            $(document).unbind("mouseleave");
            //如果已经在拖动
            if(resizing){
                resizing = false;
                //隐藏参考线
                rightLine.hide();
                leftLine.hide();
                $("body").css("user-select", "");
                //计算设置新的列宽
                doResize();
            }
        }
        /**
         * 设置新的列宽
         * @param event e目标事件
         * @return void
         */
        function doResize(){
            //计算列宽的变化值
            var newWidth = parseInt(rightLine.css("left"), 10) - resizeHeader.offset().left - resizeHeader.width();
            //设置新列宽
            var currentWidth = resizeHeader.width() + newWidth
            resizeCol.width(currentWidth);
            resizeCol1.width(currentWidth);
        }
    }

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
        colResize();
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
                var _ref = arguments.length <= 0 || arguments[0] === undefined ? { order: { startIndex: 1 }, dataSource: [] } : arguments[0];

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
});

//# sourceMappingURL=table.js.map