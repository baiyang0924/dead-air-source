# 《归队》配乐制作工程

工作平台为 Windows x64，Python 3.12.7、NumPy 2.5.5 和 SciPy 1.18.1。无需联网访问音色库。sample-list.json 对应实际调用的 89 条独立录音，音色目录包含这些录音。此外 sampler/catalog.json 与 notes.json 包含原曲选择音色时使用的候选文件名和音高索引，以复现同一组随机化演奏参数。更改为全新音区时，可能需从原始 VSCO CE 仓库另行补入相应 WAV 文件。

在当前目录执行以下命令。已有兼容环境时可以跳过安装。

    python -m pip install -r requirements.txt
    python render.py

生成的 masters 目录包含 Full、Score、Cuts 三个完整 WAV 和五个对应的配乐分轨。代码在本机从此目录独立渲染后，八份 72 秒 WAV 均与交付母带的 SHA-256 逐项一致。不同 CPU 或数学库的浮点数舍入可能带来细微差异。

- score.py 记录和声、节奏、配器与准确的秒数。
- design.py 生成打击、合成低频、三音呼叫、噪声与转场。
- palette.py 按 Git 文件对象哈希验证实际采样，执行重采样、音高映射与合成空间卷积。
- mix.py 处理动态、频段均衡和声像，打印分轨和母带。生成的 cache 中间文件可在渲染完成后清理。

各采样由 Versilian Studios 以 CC0 1.0 提供，具体来源见 VSCO-LICENSE.txt 与 sample-list.json。没有使用或装入其他项目的乐曲。
