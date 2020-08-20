/**
 *Created by xiaozui on 2016/4/26
 */
'use strict';

function _defineProperty(obj, key, value) { if (key in obj) { Object.defineProperty(obj, key, { value: value, enumerable: true, configurable: true, writable: true }); } else { obj[key] = value; } return obj; }

define(['react', 'classnames'], function (React, classNames) {
    var PropTypes = React.PropTypes;
    var PureRenderMixin = React.addons.PureRenderMixin;

    var CheckBox = React.createClass({
        displayName: "CheckBox",
        mixins: [PureRenderMixin],
        propTypes: {
            prefixCls: PropTypes.string,
            type: PropTypes.string,
            defaultChecked: PropTypes.bool,
            checked: PropTypes.bool,
            disabled: PropTypes.bool,
            onChange: PropTypes.func
        },
        getInitialState: function getInitialState() {
            var checked = false;
            if ('checked' in this.props) {
                checked = this.props.checked;
            } else {
                checked = this.props.defaultChecked;
            }
            return {
                checked: checked,
                disabled: this.props.disabled
            };
        },
        getDefaultProps: function getDefaultProps() {
            return {
                prefixCls: 'c-table-checkbox',
                type: 'checkbox',
                defaultChecked: false,
                disabled: false,
                onChange: function onChange() {}
            };
        },
        onChange: function onChange(ev) {
            var nextStatus = !this.state.checked;
            this.setState({ checked: nextStatus });
            this.props.onChange(nextStatus, ev.target);
        },
        componentWillReceiveProps: function componentWillReceiveProps(nextProps) {
            if ('checked' in nextProps) {
                this.setState({ checked: nextProps.checked });
            }
            if ('disabled' in nextProps) {
                this.setState({ disabled: nextProps.disabled });
            }
        },
        render: function render() {
            var _classNames;

            var _state = this.state;
            var checked = _state.checked;
            var disabled = _state.disabled;
            var _props = this.props;
            var prefixCls = _props.prefixCls;
            var type = _props.type;
            var clazz = classNames((_classNames = {}, _defineProperty(_classNames, prefixCls, true), _defineProperty(_classNames, prefixCls + '--checked', checked), _defineProperty(_classNames, prefixCls + '--disabled', disabled), _classNames));
            return React.createElement(
                'span',
                { className: clazz },
                React.createElement('span', { className: prefixCls + '__inner' }),
                React.createElement('input', { ref: 'checkbox',
                    checked: checked,
                    disabled: disabled,
                    type: type,
                    className: prefixCls + '__input',
                    onChange: this.onChange })
            );
        }
    });
    return CheckBox;
});

//# sourceMappingURL=checkbox.js.map