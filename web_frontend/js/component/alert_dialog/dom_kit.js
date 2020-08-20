'use strict';

define([], function () {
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
                };
            };
            addAnimationListener(el, type, fn);
        };
    })();

    var addClassName = function addClassName(el, className) {
        if (el.classList) {
            el.classList.add(className);
        } else {
            el.className += ' ' + className;
        }
    };
    var removeClassName = function removeClassName(el, className) {
        if (el.classList) {
            el.classList.remove(className);
        } else {
            el.className = el.className.replace(new RegExp('(^|\\b)' + className.split(' ').join('|') + '(\\b|$)', 'gi'), ' ');
        }
    };
    var addListener = function addListener(el, type, fn) {
        if (!el) return;
        if (el.addEventListener) {
            el.addEventListener(type, fn, false);
        } else if (el.attachEvent) {
            el.attachEvent('on' + type, fn);
        } else {
            el['on' + type] = fn;
        }
    };
    var removeListener = function removeListener(el, type, fn) {
        if (!el) return;
        if (el.removeEventListener) {
            el.removeEventListener(type, fn, false);
        } else if (el.detachEvent) {
            el.detachEvent('on' + type, fn);
        } else {
            el['on' + type] = null;
        }
    };

    var viewPortSize = function viewPortSize() {
        return {
            width: document.documentElement.clientWidth,
            height: document.documentElement.clientHeight
        };
    };
    return {
        addAnimationListener: addAnimationListener,
        addClassName: addClassName,
        removeClassName: removeClassName,
        addListener: addListener,
        removeListener: removeListener,
        viewPortSize: viewPortSize
    };
});

//# sourceMappingURL=dom_kit.js.map