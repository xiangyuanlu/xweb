"use strict";

function _defineProperty(obj, key, value) { if (key in obj) { Object.defineProperty(obj, key, { value: value, enumerable: true, configurable: true, writable: true }); } else { obj[key] = value; } return obj; }

;(function (f) {
    // CommonJS
    if (typeof exports === "object" && typeof module !== "undefined") {
        module.exports = f(require('react'), require('react-dom'), require('modernizr'), require('js/component/alert_dialog/dom_kit'), require('css!js/component/alert_dialog/alert_dialog.css'));

        // RequireJS
    } else if (typeof define === "function" && define.amd) {
            define(['react', 'react-dom', 'modernizr', 'js/component/alert_dialog/dom_kit', 'css!js/component/alert_dialog/alert_dialog.css'], f);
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

            var addAnimationListener = (function () {
                var pfx = '',
                    prefixs = ['WebKit', 'Moz', 'O', ''];
                var _upFirstChar = function _upFirstChar(str) {
                    if (!str) return;
                    return str.toLowerCase().replace(/\b(\w)|\s(\w)/g, function (c) {
                        return c.toUpperCase();
                    });
                };
                var _getEventName = function _getEventName(type) {
                    return pfx ? pfx.toLowerCase() + 'Animation' + _upFirstChar(type) : 'animation' + type;
                };
                return function (el, type, fn) {
                    for (var i = 0, len = prefixs.length; i < len; i++) {
                        pfx = prefixs[i];
                        if (pfx + 'AnimationEvent' in window) {
                            addAnimationListener = function (el, type, fn) {
                                el.addEventListener(_getEventName(type), fn, false);
                            };
                            break;
                        }
                    }
                    addAnimationListener(el, type, fn);
                };
            })();
            var viewPortSize = function viewPortSize() {
                return {
                    width: document.documentElement.clientWidth,
                    height: document.documentElement.clientHeight
                };
            };

            g.AlertDialog = f(g.React, g.React.__SECRET_DOM_DO_NOT_USE_OR_YOU_WILL_BE_FIRED, g.Modernizr, {
                addAnimationListener: addAnimationListener,
                viewPortSize: viewPortSize
            });
        }
})(function (React, ReactDOM, Modernizr, domkit) {
    var dialogSizes = {
        large: [800, 600],
        normal: [600, 400],
        mini: [600, 200]
    };
    var dialogStyle = {
        confirmBox: {
            "in": 'c-alertBox__flyIn',
            out: 'c-alertBox__flyOut'
        },
        detailBox: {
            "in": 'c-alertBox__lineIn',
            out: 'c-alertBox__lineOut'
        }
    };
    var outLineGap = 4;

    var noop = function noop() {};

    var AlertDialog = React.createClass({
        displayName: "AlertDialog",
        propTypes: {
            type: React.PropTypes.string,
            title: React.PropTypes.string,
            size: React.PropTypes.oneOfType([React.PropTypes.string, React.PropTypes.array]),
            contentStyle: React.PropTypes.object,
            confirm: React.PropTypes.string,
            cancel: React.PropTypes.string,
            other: React.PropTypes.string,
            detail: React.PropTypes.string.isRequired,
            cancelFn: React.PropTypes.func,
            confirmFn: React.PropTypes.func,
            otherFn: React.PropTypes.func,
            mountFn: React.PropTypes.func
        },
        getInitialState: function getInitialState() {
            var size = typeof this.props.size === 'string' ? dialogSizes[this.props.size] : this.props.size;
            this.size = size;
            //store the position and flag value during dragging
            this.tempState = {
                x: -size[0] / 2,
                y: -size[1] / 2,
                dragDrop: false
            };
            return {
                status: 'in',
                left: -size[0] / 2,
                top: -size[1] / 2
            };
        },
        getDefaultProps: function getDefaultProps() {
            return {
                type: "confirmBox",
                title: "确认框",
                size: "mini",
                contentStyle: { "textAlign": "center", "lineHeight": "92px" },
                confirm: "确定",
                cancel: "",
                other: "",
                otherFn: noop,
                cancelFn: noop,
                confirmFn: noop,
                mountFn: noop
            };
        },
        leaveAnimation: function leaveAnimation() {
            var node = ReactDOM.findDOMNode(this),
                parentNode = node.parentNode;
            this.setState({
                status: 'out'
            });
            ReactDOM.unmountComponentAtNode(parentNode);
            /*if(Modernizr.cssanimations) {
             domkit.addAnimationListener(node, "end", ()=>{
             ReactDOM.unmountComponentAtNode(parentNode);
             });
             }else {
             ReactDOM.unmountComponentAtNode(parentNode);
             }*/
        },
        handleCancel: function handleCancel() {
            this.props.cancelFn(this.refs.box);
            this.leaveAnimation();
        },
        handleConfirm: function handleConfirm() {
            var result = this.props.confirmFn(this.refs.box);
            if (result !== false) {
                this.leaveAnimation();
            }
        },
        handleOther: function handleOther() {
            this.props.otherFn(this.refs.box);
            this.leaveAnimation();
        },
        handleMouseDown: function handleMouseDown(ev) {
            this.tempState = {
                x: ev.pageX,
                y: ev.pageY,
                dragDrop: true
            };
            document.onmousemove = (function (e) {
                this.handleMouseMove(e);
            }).bind(this);
            document.onmouseup = (function (e) {
                this.handleMouseUp(e);
            }).bind(this);
            var iframe = document.getElementsByTagName("iframe")[0];
            if (iframe) {
                iframe.contentWindow.onmouseup = (function (e) {
                    this.handleMouseUp(e);
                }).bind(this);
            }
        },
        handleMouseMove: function handleMouseMove(ev) {
            var _tempState = this.tempState;
            var x = _tempState.x;
            var y = _tempState.y;
            var dragDrop = _tempState.dragDrop;
            var _state = this.state;
            var left = _state.left;
            var top = _state.top;

            if (!dragDrop) return;

            var rect = this.refs.box.getBoundingClientRect(),
                diffX = ev.pageX - x,
                diffY = ev.pageY - y,
                dropLeft = rect.left + diffX,
                dropTop = rect.top + diffY,
                viewSize = domkit.viewPortSize();

            this.tempState.x = ev.pageX;
            this.tempState.y = ev.pageY;

            if (dropLeft + rect.width >= viewSize.width || dropLeft <= 0) return;
            if (dropTop + rect.height >= viewSize.height || dropTop <= 0) return;

            this.updateDialogPostion(left + diffX, top + diffY);
        },
        updateDialogPostion: function updateDialogPostion(left, top) {
            this.setState({
                left: left,
                top: top
            });
        },
        handleMouseUp: function handleMouseUp(ev) {
            this.tempState.dragDrop = false;
            document.onmousemove = null;
            document.onmouseup = null;
            var iframe = document.getElementsByTagName("iframe")[0];
            if (iframe) {
                iframe.contentWindow.onmouseup = null;
            }
        },
        renderDetailBox: function renderDetailBox(clazz, boxStyle, outlineStyle) {
            var _props = this.props;
            var title = _props.title;
            var detail = _props.detail;

            return React.createElement(
                "div",
                { ref: "container", className: clazz },
                React.createElement(
                    "div",
                    { ref: "outline",
                        className: "c-alertBox__svg-outline",
                        style: outlineStyle },
                    React.createElement(
                        "svg",
                        {
                            xmlns: "http://www.w3.org/2000/svg",
                            width: "100%",
                            height: "100%",
                            viewBox: "0 0 500 308",
                            preserveAspectRatio: "none" },
                        React.createElement("rect", { ref: "rect",
                            x: "2",
                            y: "2",
                            width: "496",
                            height: "304" })
                    )
                ),
                React.createElement(
                    "div",
                    { ref: "box", className: "c-alertBox", style: boxStyle },
                    React.createElement(
                        "div",
                        { className: "c-alertBox__title",
                            onMouseDown: this.handleMouseDown },
                        React.createElement(
                            "span",
                            { className: "c-alertBox__title-detail" },
                            title
                        ),
                        React.createElement("i", { className: "c-alertBox__option-remove",
                            onClick: this.handleCancel })
                    ),
                    React.createElement("div", { className: "c-alertBox__content",
                        dangerouslySetInnerHTML: { __html: detail }
                    })
                ),
                React.createElement("div", { className: "c-alertBox__background" })
            );
        },
        renderConfirmBox: function renderConfirmBox(clazz, boxStyle, contentStyle) {
            var _props2 = this.props;
            var title = _props2.title;
            var detail = _props2.detail;
            var cancel = _props2.cancel;
            var confirm = _props2.confirm;
            var other = _props2.other;

            return React.createElement(
                "div",
                { ref: "container", className: clazz },
                React.createElement(
                    "div",
                    { ref: "box", className: "c-alertBox", style: boxStyle },
                    React.createElement(
                        "div",
                        { className: "c-alertBox__title",
                            onMouseDown: this.handleMouseDown },
                        React.createElement(
                            "span",
                            { className: "c-alertBox__title-detail" },
                            title
                        ),
                        React.createElement("i", { className: "c-alertBox__option-remove",
                            onClick: this.handleCancel })
                    ),
                    React.createElement("div", { className: "c-alertBox__content", style: contentStyle,
                        dangerouslySetInnerHTML: { __html: detail }
                    }),
                    React.createElement(
                        "div",
                        { className: "c-alertBox__option" },
                        React.createElement(
                            "button",
                            { type: "button", className: "c-alertBox__option-confirm", onClick: this.handleConfirm },
                            confirm
                        ),
                        other ? React.createElement(
                            "button",
                            { type: "button", className: "c-alertBox__option-confirm", onClick: this.handleOther },
                            other
                        ) : null,
                        cancel ? React.createElement(
                            "button",
                            { type: "button", className: "c-alertBox__option-cancel", onClick: this.handleCancel },
                            cancel
                        ) : null
                    )
                ),
                React.createElement("div", { className: "c-alertBox__background" })
            );
        },
        render: function render() {
            var _props3 = this.props;
            var type = _props3.type;
            var contentStyle = _props3.contentStyle;
            var _state2 = this.state;
            var status = _state2.status;
            var left = _state2.left;
            var top = _state2.top;
            var clazz = dialogStyle[type][status];
            var viewSize = domkit.viewPortSize();

            var size = this.size;

            var transform = Modernizr.prefixed('transform');

            var boxStyle = _defineProperty({
                width: size[0] + "px",
                height: size[1] + "px"
            }, transform, "translate3d(" + parseInt(left) + "px, " + parseInt(top) + "px, 0)");

            if (!Modernizr.csstransforms) {
                boxStyle['left'] = (viewSize.width - size[0]) / 2;
                boxStyle['top'] = (viewSize.height - size[1]) / 2;
            }

            if (type === "detailBox") {
                var outlineStyle = _defineProperty({
                    width: size[0] + outLineGap + "px",
                    height: size[1] + outLineGap + "px"
                }, transform, "translate3d(" + parseInt(left) + "px, " + parseInt(top) + "px, 0)");
                return this.renderDetailBox(clazz, boxStyle, outlineStyle);
            } else {
                return this.renderConfirmBox(clazz, boxStyle, contentStyle);
            }
        },
        componentDidMount: function componentDidMount() {
            var box = this.refs.box,
                frame = box.querySelector('iframe');
            if (frame) {
                frame.contentWindow.postParams = this.props.params;
            }
            this.props.mountFn(frame || box);
        }
    });

    var alertBoxFactory = function alertBoxFactory(_ref) {
        var type = _ref.type;
        var size = _ref.size;
        var contentStyle = _ref.contentStyle;
        var title = _ref.title;
        var detail = _ref.detail;
        var confirm = _ref.confirm;
        var cancel = _ref.cancel;
        var other = _ref.other;
        var _ref$confirmFn = _ref.confirmFn;
        var confirmFn = _ref$confirmFn === undefined ? noop : _ref$confirmFn;
        var _ref$cancelFn = _ref.cancelFn;
        var cancelFn = _ref$cancelFn === undefined ? noop : _ref$cancelFn;
        var _ref$otherFn = _ref.otherFn;
        var otherFn = _ref$otherFn === undefined ? noop : _ref$otherFn;
        var _ref$mountFn = _ref.mountFn;
        var mountFn = _ref$mountFn === undefined ? noop : _ref$mountFn;
        var _ref$params = _ref.params;
        var params = _ref$params === undefined ? {} : _ref$params;

        var oBox = document.getElementById('temp-alert-dialog-container');
        if (!oBox) {
            oBox = document.createElement('span');
            oBox.id = 'temp-alert-dialog-container';
            document.body.appendChild(oBox);
        }
        var instance = ReactDOM.render(React.createElement(AlertDialog, {
            type: type,
            title: title,
            size: size,
            contentStyle: contentStyle,
            detail: detail,
            confirm: confirm,
            cancel: cancel,
            other: other,
            cancelFn: cancelFn,
            confirmFn: confirmFn,
            otherFn: otherFn,
            mountFn: mountFn,
            params: params
        }), oBox);
        var remove = function remove() {
            if (oBox.childNodes.length) {
                instance.leaveAnimation();
            }
        };
        window.removeAlertDialog = function () {
            remove();
        };
        return {
            getDOMNode: function getDOMNode() {
                return oBox;
            },
            removeBox: function removeBox() {
                remove();
            }
        };
    };
    return {
        confirmBox: function confirmBox(_ref2) {
            var _ref2$title = _ref2.title;
            var title = _ref2$title === undefined ? '确认框' : _ref2$title;
            var _ref2$size = _ref2.size;
            var size = _ref2$size === undefined ? 'mini' : _ref2$size;
            var _ref2$contentStyle = _ref2.contentStyle;
            var contentStyle = _ref2$contentStyle === undefined ? { 'textAlign': 'center', 'lineHeight': '92px' } : _ref2$contentStyle;
            var _ref2$detail = _ref2.detail;
            var detail = _ref2$detail === undefined ? '' : _ref2$detail;
            var _ref2$confirm = _ref2.confirm;
            var confirm = _ref2$confirm === undefined ? '确定' : _ref2$confirm;
            var _ref2$cancel = _ref2.cancel;
            var cancel = _ref2$cancel === undefined ? '' : _ref2$cancel;
            var _ref2$other = _ref2.other;
            var other = _ref2$other === undefined ? '' : _ref2$other;
            var _ref2$confirmFn = _ref2.confirmFn;
            var confirmFn = _ref2$confirmFn === undefined ? noop : _ref2$confirmFn;
            var _ref2$cancelFn = _ref2.cancelFn;
            var cancelFn = _ref2$cancelFn === undefined ? noop : _ref2$cancelFn;
            var _ref2$mountFn = _ref2.mountFn;
            var mountFn = _ref2$mountFn === undefined ? noop : _ref2$mountFn;
            var _ref2$otherFn = _ref2.otherFn;
            var otherFn = _ref2$otherFn === undefined ? noop : _ref2$otherFn;

            return alertBoxFactory({
                type: 'confirmBox',
                size: size,
                contentStyle: contentStyle,
                title: title,
                detail: detail,
                confirm: confirm,
                cancel: cancel,
                other: other,
                confirmFn: confirmFn,
                cancelFn: cancelFn,
                otherFn: otherFn,
                mountFn: mountFn
            });
        },
        boardBox: function boardBox(_ref3) {
            var _ref3$title = _ref3.title;
            var title = _ref3$title === undefined ? '面板' : _ref3$title;
            var _ref3$size = _ref3.size;
            var size = _ref3$size === undefined ? 'large' : _ref3$size;
            var _ref3$detail = _ref3.detail;
            var detail = _ref3$detail === undefined ? '' : _ref3$detail;
            var _ref3$closeFn = _ref3.closeFn;
            var closeFn = _ref3$closeFn === undefined ? noop : _ref3$closeFn;
            var _ref3$mountFn = _ref3.mountFn;
            var mountFn = _ref3$mountFn === undefined ? noop : _ref3$mountFn;
            var _ref3$params = _ref3.params;
            var params = _ref3$params === undefined ? {} : _ref3$params;

            return alertBoxFactory({
                type: 'detailBox',
                title: title,
                size: size,
                detail: detail,
                confirmFn: closeFn,
                mountFn: mountFn,
                params: params
            });
        }
    };
});

//# sourceMappingURL=alert_dialog.js.map