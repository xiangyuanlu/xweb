require(['jquery', '../../js/services/alarmConfigDataService'], function($, alarmConfigDataService) {

    function Test() {
        this.init = function() {
            /* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
             *           获取告警配置测试
             *  * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * **/
            // 获取默认告警主题 - 颜色
            $('#getDefaultAlarmTheme').on('click', function() {
                var defaultThemeConfig = alarmConfigDataService.getDefaultAlarmTheme();
                $('#result').html(JSON.stringify(defaultThemeConfig));
            });

            // 同步获取告警级别信息
            $('#getAlarmLevelConfig').on('click', function() {
                var levelConfig = alarmConfigDataService.getAlarmLevelConfig();
                $('#result').html(JSON.stringify(levelConfig));
            });
            // 异步获取告警级别信息
            $('#getAlarmLevelConfigAsync').on('click', function() {
                alarmConfigDataService.getAlarmLevelConfigAsync().then(function(levelConfig) {
                    $('#result').html(JSON.stringify(levelConfig));
                }, function(eror) {

                });
            });

            // 同步获取告警主题信息
            $('#getAlarmThemeConfig').on('click', function() {
                var themeConfig = alarmConfigDataService.getAlarmThemeConfig();
                $('#result').html(JSON.stringify(themeConfig));
            });
            // 异步获取告警主题信息
            $('#getAlarmThemeConfigAsync').on('click', function() {
                alarmConfigDataService.getAlarmThemeConfigAsync().then(function(themeConfig) {
                    $('#result').html(JSON.stringify(themeConfig));
                });
            });

            // 同步获取告警显示信息
            $('#getAlarmDisplayConfig').on('click', function() {
                var displayConfig = alarmConfigDataService.getAlarmDisplayConfig();
                $('#result').html(JSON.stringify(displayConfig));
            });
            // 异步获取告警显示信息
            $('#getAlarmDisplayConfigAsync').on('click', function() {
                alarmConfigDataService.getAlarmDisplayConfigAsync().then(function(displayConfig) {
                    $('#result').html(JSON.stringify(displayConfig));
                });
            });

            /* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
            *           保存告警配置测试
            *  * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * **/
            // 保存告警级别
            var VOICE_NOTIFY_NONE = 'none';
            var VOICE_NOTIFY_VOICE = 'voice';
            var VOICE_NOTIFY_TEXT = 'text';
            var VOICE_FILE_PREFIX = 'voiceFileLevel'
            $('#saveAlarmLevelConfig').on('click', function() {
                var alarmLevelConfig = {
                    "levels": [
                        {
                            "level": "1",
                            "enable": "true",
                            "name": "一级告警",
                            "voice_notify": "none"
                        },
                        {
                            "level": "2",
                            "enable": "true",
                            "name": "二级告警",
                            "voice_notify": "voice",
                            "notify_para": "fatal.wav"
                        },
                        {
                            "level": "3",
                            "enable": "true",
                            "name": "三级告警",
                            "voice_notify": "voice"
                        },
                        {
                            "level": "4",
                            "name": "四级告警",
                            "enable": "true",
                            "voice_notify": "text",
                            "notify_para": "0_0_1_0"
                        },
                        {
                            "level": "5",
                            "enable": "true",
                            "name": "五级告警",
                            "voice_notify": "text",
                            "notify_para": "0_0_1_0"
                        }
                    ]
                };
                var voices = [];

                alarmLevelConfig.levels.forEach(function(alarmLevel) {
                    if(alarmLevel.voice_notify === VOICE_NOTIFY_VOICE) {
                        voices.push({
                            level: alarmLevel.level,
                            file: $('#' + VOICE_FILE_PREFIX + alarmLevel.level)[0]
                        });
                    }
                });

                alarmConfigDataService.saveAlarmLevelConfig(alarmLevelConfig, voices).then(function(result) {
                    $('#result').html(JSON.stringify(result));
                }, function(reason) {
                    $('#result').html(JSON.stringify(reason));
                });
            });

            // 保存告警主题
            $('#saveAlarmThemeConfig').on('click', function() {
                var alarmThemeConfig = {
                        "themes": [
                            {
                                "theme_name": "light_color",
                                "levels": [
                                    {
                                        "level": "1",
                                        "name": "一级告警",
                                        "color": "#e0e0e0"
                                    },
                                    {
                                        "level": "2",
                                        "name": "二级告警",
                                        "color": "#e0e0e0"
                                    },
                                    {
                                        "level": "3",
                                        "name": "三级告警",
                                        "color": "#e0e0e0"
                                    },
                                    {
                                        "level": "4",
                                        "name": "四级告警",
                                        "color": "#e0e0e0"
                                    },
                                    {
                                        "level": "5",
                                        "name": "五级告警",
                                        "color": "#e0e0e0"
                                    }
                                ]
                            },
                            {
                                "theme_name": "deep_color",
                                "levels": [
                                    {
                                        "level": "1",
                                        "name": "一级告警",
                                        "color": "#e0e0e0"
                                    },
                                    {
                                        "level": "2",
                                        "name": "二级告警",
                                        "color": "#e0e0e0"
                                    },
                                    {
                                        "level": "3",
                                        "name": "三级告警",
                                        "color": "#e0e0e0"
                                    },
                                    {
                                        "level": "4",
                                        "name": "四级告警",
                                        "color": "#e0e0e0"
                                    },
                                    {
                                        "level": "5",
                                        "name": "五级告警",
                                        "color": "#e0e0e0"
                                    }
                                ]
                            }
                        ]
                    };

                alarmConfigDataService.saveAlarmThemeConfig(alarmThemeConfig).then(function(result) {
                    $('#result').html(JSON.stringify(result));
                }, function(reason) {
                    $('#result').html(JSON.stringify(reason));
                });
            });
            // 重置告警主题
            $('#resetAlarmTheme').on('click', function() {
                alarmConfigDataService.resetAlarmTheme().then(function(result) {
                    $('#result').html(JSON.stringify(result));
                }, function(reason) {
                    $('#result').html(JSON.stringify(reason));
                });
            });

            // 保存告警显示
            $('#saveAlarmDisplayConfig').on('click', function() {
                var alarmDisplayConfig = {
                    "real_alarms": "80",
                    "list_confirm_disappear": "true",
                    "display_level": "1",
                    "influence_level": "1",
                    "space_confirm_disappear": "true"
                };

                alarmConfigDataService.saveAlarmDisplayConfig(alarmDisplayConfig).then(function(result) {
                    $('#result').html(JSON.stringify(result));
                }, function(reason) {
                    $('#result').html(JSON.stringify(reason));
                });
            });
        }
    }
    var test = new Test();
    test.init();
});