'use strict';

define(['jquery', 'underscore'], function ($, _) {
    var FILE_UPLOAD_URL = '/api/v2/file/upload';
    var ALARM_LEVEL_URL = '/api/v2/project/alarm_level';
    var ALARM_THEME_URL = '/api/v2/project/alarm_theme';
    var ALARM_DISPLAY_URL = '/api/v2/project/alarm_display';
    var RECOVER_ALARM_VOICE_URL = '/api/v2/project/alarm_recover';
    var RECOVER_ALARM_CONFIG_URL = '/api/v2/project/setting/default';
    var ALARM_CONFIRM_TYPE_URL = '/api/v2/project/confirm_type';
    var DEFAULT_ALARM_THEME = {
        "themes": [{
            "theme_name": "light_color",
            "levels": [{
                "level": "1",
                "color": "#D30000"
            }, {
                "level": "2",
                "color": "#FF6400"
            }, {
                "level": "3",
                "color": "#FFE42F"
            }, {
                "level": "4",
                "color": "#FFC896"
            }, {
                "level": "5",
                "color": "#FFD6C4"
            }, {
                "level": "6",
                "color": "#87C4E2"
            }, {
                "level": "7",
                "color": "#87C4E2"
            }, {
                "level": "8",
                "color": "#87C4E2"
            }, {
                "level": "9",
                "color": "#87C4E2"
            }, {
                "level": "10",
                "color": "#87C4E2"
            }]
        }, {
            "theme_name": "deep_color",
            "levels": [{
                "level": "1",
                "color": "#D30000"
            }, {
                "level": "2",
                "color": "#FF6400"
            }, {
                "level": "3",
                "color": "#FFE42F"
            }, {
                "level": "4",
                "color": "#FFC896"
            }, {
                "level": "5",
                "color": "#FFD6C4"
            }, {
                "level": "6",
                "color": "#87C4E2"
            }, {
                "level": "7",
                "color": "#87C4E2"
            }, {
                "level": "8",
                "color": "#87C4E2"
            }, {
                "level": "9",
                "color": "#87C4E2"
            }, {
                "level": "10",
                "color": "#87C4E2"
            }]
        }]
    };

    // 获取告警配置 | 同步
    function _getAlarmConfig(url) {
        var result = null;
        $.ajax({
            type: 'GET',
            url: url,
            async: false,
            dataType: "json",
            success: function success(data) {
                if (data.error_code === "00") {
                    result = data.data;
                }
            },
            error: (function (_error) {
                function error(_x) {
                    return _error.apply(this, arguments);
                }

                error.toString = function () {
                    return _error.toString();
                };

                return error;
            })(function (error) {
                //console.log('获取告警数据失败' + JSON.stringify(error));
            })
        });

        return result;
    }

    // 获取告警配置 | 异步
    function _getAlarmConfigAsync(url) {
        return $.ajax({
            type: 'GET',
            url: url,
            dataType: "json"
        }).then(function (data) {
            if (data.error_code === "00") {
                return data.data;
            }
            //console.log('获取告警数据失败' + JSON.stringify(data));
            return null;
        });
    }

    // 恢复告警配置 | 同步
    function _recoverAlarmConfig(config_type) {
        var option = {
            type: config_type
        };
        $.ajax({
            type: 'POST',
            url: RECOVER_ALARM_CONFIG_URL,
            dataType: 'json',
            contentType: 'application/json',
            data: JSON.stringify(option),
            success: function success(json) {
                if (json.error_code === '00') {
                    return json.data;
                }
            },
            error: function error() {
                //console.log('恢复初始值失败！' + JSON.stringify(error));
            }
        });
    }

    // 恢复告警配置 | 异步
    function _recoverAlarmConfigAsync(config_type) {
        var option = {
            type: config_type
        };
        return $.ajax({
            type: 'POST',
            url: RECOVER_ALARM_CONFIG_URL,
            dataType: 'json',
            contentType: 'application/json',
            data: JSON.stringify(option)
        }).then(function (json) {
            if (json.error_code === '00') {
                return json.data;
            }
            //console.log('恢复初始值失败！' + JSON.stringify(json));
            return null;
        });
    }

    // 恢复单条告警语音 | 同步
    function _recoverAlarmSingleVoice(level) {
        var option = {
            get_voice: {
                level: level
            }
        };
        $.ajax({
            type: 'POST',
            url: RECOVER_ALARM_VOICE_URL,
            async: false,
            dataType: 'json',
            contentType: 'application/json',
            data: JSON.stringify(option),
            success: function success(json) {
                if (json.error_code === '00') {
                    return json.data;
                }
            },
            error: function () {
                console.log('恢复单条语音失败！' + JSON.stringify(error));
            }
        });
    }

    // 恢复单条告警语音 | 异步
    function _recoverAlarmSingleVoiceAsync(level){
        var option = {
            get_voice: {
                level: level
            }
        };
        return $.ajax({
            type: 'POST',
            url: RECOVER_ALARM_VOICE_URL,
            dataType: 'json',
            contentType:'application/json',
            data: JSON.stringify(option)
        }).then(function (json) {
            if(json.error_code === '00'){
                return json.data;
            }
            //console.log('恢复初始值失败！' + JSON.stringify(json));
            return null;
        });
    }


    /**
     * 获取默认告警主题 - 只含颜色值
     * @returns {{themes: *[]}}
     */
    function getDefaultAlarmTheme() {
        return DEFAULT_ALARM_THEME;
    }

    /**
     * 异步获取告警等级信息
     * @returns $.Deferred
     */
    function getAlarmLevelConfigAsync() {
        return _getAlarmConfigAsync(ALARM_LEVEL_URL);
    }

    /**
     * 同步获取告警信息
     * @returns $.Deferred
     */
    function getAlarmTypesConfig() {
        return _getAlarmConfig(ALARM_CONFIRM_TYPE_URL);
    }

    /**
     * 同步获取告警等级信息
     * @returns { levels: { ... }}
     */
    function getAlarmLevelConfig() {
        return _getAlarmConfig(ALARM_LEVEL_URL);
    }

    /**
     * 异步获取告警主题信息
     * @returns $.Deferred
     */
    function getAlarmThemeConfigAsync() {
        return _getAlarmConfigAsync(ALARM_THEME_URL);
    }

    /**
     * 同步获取告警主题信息
     * @returns { themes: { ... }}
     */
    function getAlarmThemeConfig() {
        return _getAlarmConfig(ALARM_THEME_URL);
    }

    /**
     * 异步获取告警显示信息
     * @returns $.Deferred
     */
    function getAlarmDisplayConfigAsync() {
        return _getAlarmConfigAsync(ALARM_DISPLAY_URL);
    }

    /**
     * 同步获取告警显示信息
     * @returns { }
     */
    function getAlarmDisplayConfig() {
        return _getAlarmConfig(ALARM_DISPLAY_URL);
    }

    /**
     * 异步 恢复初始值 | 等级
     * */
    function recoverAlarmLevelConfigAsync() {
        var config_type = 'alarm_level';
        return _recoverAlarmConfigAsync(config_type);
    }

    /**
     * 同步 恢复初始值 | 等级
     * */
    function recoverAlarmLevelConfig() {
        var config_type = 'alarm_level';
        return _recoverAlarmConfig(config_type);
    }

    /**
     * 异步 恢复初始值 | 主题
     * */
    function recoverAlarmThemeConfigAsync() {
        var config_type = 'alarm_theme';
        return _recoverAlarmConfigAsync(config_type);
    }

    /**
     * 同步 恢复初始值 | 主题
     * */
    function recoverAlarmThemeConfig() {
        var config_type = 'alarm_theme';
        return _recoverAlarmConfig(config_type);
    }

    /**
     * 异步 恢复初始值 | 显示
     * */
    function recoverAlarmDisplayConfigAsync() {
        var config_type = 'alarm_display';
        return _recoverAlarmConfigAsync(config_type);
    }

    /**
     * 同步 恢复初始值 | 显示
     * */
    function recoverAlarmDisplayConfig() {
        var config_type = 'alarm_display';
        return _recoverAlarmConfig(config_type);
    }

    function recoverAlarmConfirmConfigAsync() {
        var config_type = 'confirm_type';
        return _recoverAlarmConfigAsync(config_type);
    }

    function _saveAlarmConfig(url, configData) {
        return $.ajax({
            url: url,
            type: 'POST',
            dataType: 'json',
            contentType: 'application/json',
            data: JSON.stringify(configData)
        }).then(function (result) {
            if (result.error_code === '00') {
                return {
                    code: 0,
                    message: 'ok',
                    source: result
                };
            }
            return {
                code: 1,
                message: '保存告警配置失败',
                source: error
            };
        }, function (error) {
            return {
                code: 1,
                message: '保存告警配置失败',
                source: error
            };
        });
    }

    /**
     * 异步 恢复单条语音
     * */
    function recoverAlarmSingleVoiceAsync(level) {
        return _recoverAlarmSingleVoiceAsync(level);
    }

    /**
     * 同步 恢复单条语音
     * */
    function recoverAlarmSingleVoice(level) {
        return _recoverAlarmSingleVoice(level);
    }

    // 重置并保护至后端（使用defaultAlarmTheme配置）
    function resetAlarmTheme() {
        return saveAlarmThemeConfig(DEFAULT_ALARM_THEME);
    }

    /**
     * 上传语音文件，并且保存告警配置信息
     * @param alarmLevelConfigs 告警配置Json, e.g. {levels: { .. }}
     * @param voices 语音文件， e.g. [{level: 1, file: $('#fileInput_1')[0]}, .. ]
     * @returns {Promise.<TResult>}
     */
    function saveAlarmLevelConfig(alarmLevelConfig, voices) {
        var voicesLength = voices ? voices.length : 0;

        // 上传所有语音文件
        var promises = [];
        for (var i = 0; i < voicesLength; i++) {
            var voice = voices[i];

            var formData = new FormData();
            formData.append('picture', voice.file.files[0]);
            promises.push($.ajax({
                url: FILE_UPLOAD_URL,
                type: 'POST',
                processData: false,
                contentType: false,
                data: formData
            }));
        }

        // 根据返回的语音文件名，更新alarmLevelConfig 数据
        return $.when.apply($, promises).then(function () {
            for (var i = 0; i < voicesLength; i++) {
                var response = voicesLength === 1 ? arguments : arguments[i];
                if (response[1] === 'success') {
                    var fileName = response[0].data.filename;
                    var theLevel = voices[i].level;

                    var alarmLevel = _.find(alarmLevelConfig.levels, function (alarmLevel) {
                        return alarmLevel.level == theLevel;
                    });

                    alarmLevel.notify_para.voice_name = fileName;
                }
            }

            return $.ajax({
                url: ALARM_LEVEL_URL,
                type: 'POST',
                dataType: 'json',
                contentType: 'application/json',
                data: JSON.stringify(alarmLevelConfig)
            });
        }, function (error) {
            return {
                code: 1,
                message: '上传语音文件失败',
                source: error
            };
        }).then(function (result) {
            return {
                code: 0,
                message: 'ok',
                source: result
            };
        }, function (error) {
            if (error.code === 1) {
                return error;
            }

            return {
                code: 2,
                message: '保存告警配置失败',
                source: error
            };
        });
    }

    function saveAlarmThemeConfig(alarmThemeConfig) {
        return _saveAlarmConfig(ALARM_THEME_URL, alarmThemeConfig);
    }

    function saveAlarmDisplayConfig(alarmDisplayConfig) {
        return _saveAlarmConfig(ALARM_DISPLAY_URL, alarmDisplayConfig);
    }

    return {
        getDefaultAlarmTheme: getDefaultAlarmTheme,
        getAlarmLevelConfig: getAlarmLevelConfig,
        getAlarmLevelConfigAsync: getAlarmLevelConfigAsync,
        getAlarmThemeConfig: getAlarmThemeConfig,
        getAlarmThemeConfigAsync: getAlarmThemeConfigAsync,
        getAlarmDisplayConfig: getAlarmDisplayConfig,
        getAlarmDisplayConfigAsync: getAlarmDisplayConfigAsync,
        getAlarmTypesConfig: getAlarmTypesConfig,

        recoverAlarmLevelConfig: recoverAlarmLevelConfig,
        recoverAlarmLevelConfigAsync: recoverAlarmLevelConfigAsync,
        recoverAlarmThemeConfig: recoverAlarmThemeConfig,
        recoverAlarmThemeConfigAsync: recoverAlarmThemeConfigAsync,
        recoverAlarmDisplayConfig: recoverAlarmDisplayConfig,
        recoverAlarmDisplayConfigAsync: recoverAlarmDisplayConfigAsync,
        recoverAlarmConfirmConfigAsync: recoverAlarmConfirmConfigAsync,

        recoverAlarmSingleVoiceAsync: recoverAlarmSingleVoiceAsync,
        recoverAlarmSingleVoice: recoverAlarmSingleVoice,

        resetAlarmTheme: resetAlarmTheme,
        saveAlarmLevelConfig: saveAlarmLevelConfig,
        saveAlarmThemeConfig: saveAlarmThemeConfig,
        saveAlarmDisplayConfig: saveAlarmDisplayConfig
    };
});

//# sourceMappingURL=alarmConfigDataService.js.map

//# sourceMappingURL=alarmConfigDataService.js.map