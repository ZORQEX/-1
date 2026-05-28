# PowerShell helper to push this project to GitHub
# Usage: open PowerShell in repository root and run: .\push_to_github.ps1

param()

function Write-Err($m){ Write-Host $m -ForegroundColor Red }
function Write-Ok($m){ Write-Host $m -ForegroundColor Green }

# Ensure git exists
if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
	Write-Err "Git not found. Install Git and try again: https://git-scm.com/downloads"
	exit 1
}

# Ensure current directory has files
$cwd = Get-Location
Write-Host "Working directory: $cwd"

# Init repo if needed
if (-not (Test-Path .git)) {
	git init | Out-Null
	Write-Ok "Initialized empty git repository"
}

# Add files and commit
git add --all
$commitMessage = "Add console RPG C++ game"
try {
	git commit -m "$commitMessage" -q
	Write-Ok "Committed files"
} catch {
	Write-Host "Nothing to commit or commit failed; continuing..."
}

# Try GitHub CLI
if (Get-Command gh -ErrorAction SilentlyContinue) {
	Write-Host "GitHub CLI found. You will be prompted to sign in if necessary."
	$repoName = Read-Host "Enter GitHub repository name (e.g. igranomer1). Leave empty to use current folder name"
	if ([string]::IsNullOrWhiteSpace($repoName)) {
		$repoName = (Get-Item .).Name
	}
	$visibility = Read-Host "Public or private? (public/private) [public]"
	if ($visibility -ne "private") { $visibility = "public" }
	try {
		gh repo create $repoName --$visibility --source=. --remote=origin --push --confirm
		Write-Ok "Repository created and pushed to GitHub as origin/$repoName"
		exit 0
	} catch {
		Write-Err "gh repo create failed: $_.Exception.Message"
		Write-Host "You can fallback to manual remote setup."
	}
}

# Fallback: ask for remote URL
$remoteUrl = Read-Host "Enter Git remote URL (e.g. https://github.com/username/repo.git)"
if ([string]::IsNullOrWhiteSpace($remoteUrl)) {
	Write-Err "No remote provided. Aborting."
	exit 1
}

# Add remote and push
try {
	git remote remove origin -q 2>$null
} catch {}

git remote add origin $remoteUrl
git branch -M main
Write-Host "Pushing to origin main..."
try {
	git push -u origin main
	Write-Ok "Pushed successfully"
} catch {
	Write-Err "Push failed: $_.Exception.Message"
	Write-Host "If authentication fails, set up Git credentials (HTTPS) or add an SSH key."
	exit 1
}
