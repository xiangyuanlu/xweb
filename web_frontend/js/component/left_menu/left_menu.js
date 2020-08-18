/**
 * Created by xiaozui on 2016/5/10.
 */
'use strict';

define(['react', 'react-dom', 'classnames', 'theme', 'css!js/component/left_menu/left_menu.css'], function (React, ReactDOM, classNames, theme) {
    var ReactCSSTransitionGroup = React.addons.CSSTransitionGroup;
    var LeftMenu = React.createClass({
        displayName: 'LeftMenu',
        propTypes: {
            items: React.PropTypes.array.isRequired,
            onChange: React.PropTypes.func.isRequired,
            show: React.PropTypes.object
        },
        getDefaultProps: function getDefaultProps() {
            return {
                show: {
                    level1: null,
                    level2: null
                }
            };
        },
        getInitialState: function getInitialState() {
            return this.updateCurrentLevel(this.props.show);
        },
        updateCurrentLevel: function updateCurrentLevel(_ref) {
            var level1 = _ref.level1;
            var level2 = _ref.level2;

            return {
                currentLevel1: {
                    status: false,
                    value: level1
                },
                currentLevel2: {
                    parent: level1,
                    value: level2
                }
            };
        },
        toggleLevel1: function toggleLevel1(value, status, item) {
            if (value != this.state.currentLevel1.value) {
                this.setState({
                    currentLevel1: {
                        status: status,
                        value: value
                    }
                });
            } else {
                this.setState({
                    currentLevel1: {
                        status: this.state.currentLevel1.status ? false : true,
                        value: value
                    }
                });
            }

            if (!item.subMenu) {
                this.props.onChange(item);
                this.setState({
                    currentLevel2: {
                        parent: value,
                        value: null
                    }
                });
            }
        },
        toggleLevel2: function toggleLevel2(value, parent, item) {
            this.setState({
                currentLevel2: {
                    parent: parent,
                    value: value
                }
            });
            this.props.onChange(item);
        },
        renderLevel1: function renderLevel1() {
            var _this = this;

            var items = this.props.items;
            var currentLevel1 = this.state.currentLevel1;

            return items.map(function (item, i) {
                var current = currentLevel1.value === item.name && currentLevel1.status,
                    hasChild = item.subMenu,
                    clazz = classNames({
                    "c-leftMenu__level-1__item": hasChild,
                    "c-leftMenu__level-1__item--current": hasChild && current,
                    "c-leftMenu__level-1__no-child--current": !hasChild && current
                });
                return React.createElement(
                    'li',
                    { className: clazz, key: i },
                    React.createElement(
                        'span',
                        { className: 'c-leftMenu__level-1__item-title',
                            onClick: _this.toggleLevel1.bind(_this, item.name, true, item)
                        },
                        item.name
                    ),
                    _this.renderLevel2(hasChild, item, current)
                );
            });
        },
        renderLevel2: function renderLevel2(hasChild, lis, current) {
            if (!hasChild) return null;

            var len = (lis.subMenu || []).length,
                style = {
                height: 50 * len + 'px'
            };
            return React.createElement(
                'ul',
                { className: 'c-leftMenu__level-2', style: current ? style : null },
                this.renderLevel2Li(lis)
            );
        },
        renderLevel2Li: function renderLevel2Li(items) {
            var _this2 = this;

            var _state = this.state;
            var currentLevel1 = _state.currentLevel1;
            var currentLevel2 = _state.currentLevel2;

            var current = currentLevel1.value === currentLevel2.parent ? currentLevel2.value : null;

            return items.subMenu.map(function (item, i) {
                var clazz = classNames({
                    "c-leftMenu__level-2__item": true,
                    "c-leftMenu__level-2__item--current": current === item.name
                });
                return React.createElement(
                    'li',
                    { className: clazz, key: i,
                        onClick: _this2.toggleLevel2.bind(_this2, item.name, currentLevel1.value, item)
                    },
                    item.name
                );
            });
        },
        render: function render() {
            return React.createElement(
                'section',
                { className: 'c-leftMenu' },
                React.createElement(
                    'ul',
                    { className: 'c-leftMenu__level-1' },
                    this.renderLevel1()
                )
            );
        },
        componentWillReceiveProps: function componentWillReceiveProps(nextProps) {
            /*if(this.props.show.level1 !== nextProps.show.level1 ||
                this.props.show.level2 !== nextProps.show.level2) {
                let current = this.updateCurrentLevel(nextProps.show);
                this.setState(current);
            }*/
            var current = this.updateCurrentLevel(nextProps.show);
            this.setState(current);
        } /*,
          shouldComponentUpdate(nextProps, nextState){
             return nextState.currentLevel1.value != this.state.currentLevel1.value || nextState.currentLevel2.value != this.state.currentLevel2.value;
          }*/
    });
    return function (el, items, current) {
        if (items === undefined) items = [];
        var onChange = arguments.length <= 3 || arguments[3] === undefined ? function () {} : arguments[3];

        var instance = ReactDOM.render(React.createElement(LeftMenu, { items: items, show: current, onChange: onChange }), el);
        return {
            toggleLevel1: function toggleLevel1(value, status, item) {
                instance.toggleLevel1(value, status, item);
            },
            toggleLevel2: function toggleLevel2(value, parent, item) {
                instance.toggleLevel2(value, parent, item);
            }
        };
    };
});

//# sourceMappingURL=left_menu.js.map