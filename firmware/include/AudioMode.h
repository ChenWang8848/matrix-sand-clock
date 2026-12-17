#ifndef AUDIO_MODE_H
#define AUDIO_MODE_H

#include <Arduino.h>
#include "Config.h"
#include "HT1632C_32x8.h"

class AudioMode {
public:
    void begin() {
        _noise_floor = 12.0f;
        _dynamic_max = 60.0f;
        for (int i = 0; i < 32; i++) {
            _col_height[i] = 0.0f;
            _col_peak[i] = 0.0f;
            _peak_speed[i] = 0.0f;
        }
    }

    void update(HT1632C_32x8& matrix) {
        // 控制刷新率在 40~50 FPS (每 22ms 一帧)
        static float dc=381;
        static int low=1024,high=-1024;
        static uint32_t last=0;
        static int count=0;
        uint32_t now=micros();
        if(now-last<310)return;
        if(now-last>50000){count=0;low=1024;high=-1024;}
        last=now;
        int raw=analogRead(PIN_MIC);
        dc+=(raw-dc)*0.005f;
        int val=raw-int(dc);
        if(val<low)low=val;
        if(val>high)high=val;
        if(++count<64)return;
        int vpp=high-low;
        count=0;low=1024;high=-1024;
        if (vpp < _noise_floor) {
            _noise_floor = _noise_floor * 0.90f + (float)vpp * 0.10f;
        } else {
            _noise_floor = _noise_floor * 0.995f + (float)vpp * 0.005f;
        }

        // 提取有效音频能量 (扣除底噪)
        float net_amp = (float)vpp - _noise_floor;
        if (net_amp < 3.0f) net_amp = 0.0f;

        // 动态最大值自适应调节 (让小声有动感，大声不爆顶)
        if (net_amp > _dynamic_max) {
            _dynamic_max = _dynamic_max * 0.6f + net_amp * 0.4f;
        } else {
            _dynamic_max = _dynamic_max * 0.996f + 25.0f * 0.004f;
        }
        if (_dynamic_max < 20.0f) _dynamic_max = 20.0f;

        // 计算当前中心主音量高度 (0.0 ~ 8.0)
        float target_center_h = (net_amp / _dynamic_max) * 8.0f;
        if (target_center_h > 8.0f) target_center_h = 8.0f;

        // 3. 中心向两侧扩散声波物理模型
        // 中心列 (15, 16) 瞬时拉起 (Attack)，两侧带有轻微相位延迟与衰减
        float current_center = _col_height[15];
        if (target_center_h > current_center) {
            current_center = current_center * 0.4f + target_center_h * 0.6f; // 快速上升
        } else {
            current_center = current_center * 0.82f; // 平滑衰减
        }
        _col_height[15] = current_center;
        _col_height[16] = current_center;

        // 向两侧 (0~14 与 17~31) 涟漪扩散
        for (int i = 14; i >= 0; i--) {
            float prev = _col_height[i + 1];
            _col_height[i] = _col_height[i] * 0.55f + prev * 0.42f;
        }
        for (int i = 17; i < 32; i++) {
            float prev = _col_height[i - 1];
            _col_height[i] = _col_height[i] * 0.55f + prev * 0.42f;
        }

        // 4. 重力下落浮动点 (Peak Drop) 计算与点阵渲染
        matrix.clear();

        for (int x = 0; x < 32; x++) {
            int bar_h = (int)(_col_height[x] + 0.5f);
            if (bar_h > 8) bar_h = 8;

            // 绘制主柱体 (底部向顶部长出)
            for (int h = 0; h < bar_h; h++) {
                matrix.setPixel(x, 7 - h, 1);
            }

            // 浮动峰值点物理下落更新
            if ((float)bar_h >= _col_peak[x]) {
                _col_peak[x] = (float)bar_h;
                _peak_speed[x] = 0.0f;
            } else {
                _peak_speed[x] += 0.05f; // 重力加速度
                _col_peak[x] -= _peak_speed[x];
                if (_col_peak[x] < 0.0f) _col_peak[x] = 0.0f;
            }

            // 绘制浮动峰值点
            int peak_y = 7 - (int)(_col_peak[x] + 0.5f);
            if (peak_y >= 0 && peak_y < 8) {
                matrix.setPixel(x, peak_y, 1);
            }
        }

        matrix.update();
    }

private:
    
    float _noise_floor = 12.0f;
    float _dynamic_max = 60.0f;
    float _col_height[32];
    float _col_peak[32];
    float _peak_speed[32];
};

#endif // AUDIO_MODE_H

