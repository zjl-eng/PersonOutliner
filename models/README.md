# 模型文件说明

请将 YOLO ONNX 模型文件放入此目录。

## 推荐模型

### YOLOv8n-seg (推荐)

轻量级人物分割模型，速度和精度的最佳平衡。

- **输入尺寸**: 640 x 640
- **输出**: 边界框 + 实例分割 mask
- **类别**: 80 类 COCO（person = class 0）
- **速度**: CPU 约 200ms/帧

### 下载方式

#### 方法 1: Python 导出（推荐）

```bash
pip install ultralytics onnx
python -c "from ultralytics import YOLO; m = YOLO('yolov8n-seg.pt'); m.export(format='onnx', imgsz=640)"
```

导出文件: `yolov8n-seg.onnx`

#### 方法 2: 直接下载预导出模型

从以下地址下载:
- YOLOv8n-seg: https://github.com/ultralytics/assets/releases (搜索 yolov8n-seg.onnx)
- 或使用其他 YOLO 变体: yolov8s-seg, yolov8m-seg, yolov11n-seg

## 模型选择建议

| 模型 | 速度 | 精度 | 推荐场景 |
|------|------|------|----------|
| yolov8n-seg.onnx | ★★★★★ | ★★★ | 日常使用、快速预览 |
| yolov8s-seg.onnx | ★★★★ | ★★★★ | 精度和速度平衡 |
| yolov8m-seg.onnx | ★★★ | ★★★★★ | 高质量输出 |

## 注意事项

- 仅支持 ONNX 格式（.onnx）
- 模型文件通常为 10-30 MB
- 第一次加载可能需要几秒钟初始化时间
- 如果只有检测模型（无分割输出），轮廓将基于边界框生成
