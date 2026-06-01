上传与推送说明 / Upload & Push Instructions

中文说明：

1) 本地打包（Windows PowerShell）：

```powershell
# 在项目根目录运行：
Compress-Archive -Path * -DestinationPath SmartCamTFT.zip
```

2) 使用 Git 上传到 GitHub（手动创建仓库或使用 gh CLI）：

手动（网页创建仓库后）：

```bash
git init
git add .
git commit -m "Initial commit"
git branch -M main
git remote add origin https://github.com/<你的用户名>/<仓库名>.git
git push -u origin main
```

使用 GitHub CLI（如果已安装并登录）：

```bash
gh repo create <你的用户名>/<仓库名> --public --source=. --remote=origin --push
```

3) 如果你希望我代为推送：
- 请提供已存在的仓库 HTTPS URL（例如 https://github.com/yourname/repo.git）。
- 我不能直接接收你的密码/令牌，请选择一种安全方式：
  - 你可以在本地执行上述命令；或
  - 如果你愿意，可在 GitHub 上创建仓库并将我邀请为协作者（或提供临时仓库 URL），然后我可以提供后续自动化脚本供你在本地执行。

4) 上传发布到 Releases（可选）：
- 在 GitHub 页面上创建 Release，并上传 `SmartCamTFT.zip`。
- 或使用 gh：

```bash
gh release create v1.0.0 SmartCamTFT.zip --title "v1.0.0" --notes "Initial release"
```

——

English instructions:

1) Create a ZIP archive locally (PowerShell):

```powershell
Compress-Archive -Path * -DestinationPath SmartCamTFT.zip
```

2) Push to GitHub using Git (create repo on GitHub first or use gh CLI):

Manual (after creating a repo on GitHub web):

```bash
git init
git add .
git commit -m "Initial commit"
git branch -M main
git remote add origin https://github.com/<your-username>/<repo-name>.git
git push -u origin main
```

Using GitHub CLI:

```bash
gh repo create <your-username>/<repo-name> --public --source=. --remote=origin --push
```

3) If you want me to push for you:
- Provide the existing repository HTTPS URL (e.g. https://github.com/yourname/repo.git).
- For security, do not share passwords or tokens here. Preferred options:
  - You run the commands locally (recommended); or
  - Create the repo and add me as a collaborator, then I can provide scripts and instructions to finalize.

4) Create a GitHub Release (optional):

```bash
gh release create v1.0.0 SmartCamTFT.zip --title "v1.0.0" --notes "Initial release"
```


If you want, I can now:
- 生成压缩包 `SmartCamTFT.zip`（我会在仓库根目录创建）；或
- 在你提供仓库 HTTPS URL 后，帮你准备一套自动推送脚本（无需在此处发送令牌）。
