echo Test an executable.
echo Usage: sh test.sh [executable path] [arguments]

# Check if executable is specified
if [ "$#" -lt "1" ]; then
  echo "Specify an executable."
  exit 1
fi
executable=$1

# Deploy Mesa3D lavapipe software Vulkan driver on Windows when no Vulkan driver is available (CI runners)
case "$(uname -s)" in
MINGW*|MSYS*)
  exe_dir=$(dirname "${executable}")
  if ! [ -f "${exe_dir}/vulkan_lvp.dll" ] && command -v powershell.exe >/dev/null 2>&1; then
    if powershell.exe -NoProfile -Command "\$k1 = (Get-Item 'HKLM:\SOFTWARE\Khronos\Vulkan\Drivers' -ErrorAction SilentlyContinue).Property; \$k2 = (Get-Item 'HKCU:\SOFTWARE\Khronos\Vulkan\Drivers' -ErrorAction SilentlyContinue).Property; \$j = Get-ChildItem \"\$env:SystemRoot\System32\DriverStore\FileRepository\" -Recurse -Filter '*.json' -ErrorAction SilentlyContinue; if (\$k1 -or \$k2 -or \$j) { exit 1 } else { exit 0 }"; then
      if command -v 7z >/dev/null 2>&1; then
        mesa_version=26.2.5
        mesa_dir=$(mktemp -d)
        echo "No Vulkan driver found, deploying Mesa3D lavapipe software Vulkan driver"
        curl -L -o ${mesa_dir}/mesa.7z https://github.com/pal1000/mesa-dist-win/releases/download/${mesa_version}/mesa3d-${mesa_version}-release-msvc.7z
        7z x ${mesa_dir}/mesa.7z -o${mesa_dir}/mesa >/dev/null
        cp ${mesa_dir}/mesa/x64/*.dll ${exe_dir}/
        icd_json=$(find ${mesa_dir}/mesa/x64 -name "lvp_icd*.json" | head -n 1)
        if [ -z "${icd_json}" ]; then
          icd_json=$(find ${mesa_dir}/mesa/x64 -name "*_icd*.json" | head -n 1)
        fi
        if [ -n "${icd_json}" ]; then
          cp "${icd_json}" ${exe_dir}/
          # pwd -W returns a Windows-native path (D:/...) in git-bash; the Vulkan loader cannot read MSYS-style /d/... paths
          exe_dir_abs=$(cd "${exe_dir}" && pwd -W)
          json_abs="${exe_dir_abs}/$(basename "${icd_json}")"
          export VK_DRIVER_FILES="${json_abs}"
          export VK_ICD_FILENAMES="${json_abs}"
          # Make the loader print why it accepts or rejects the software ICD
          export VK_LOADER_DEBUG=all
          # CI runners run elevated and the loader ignores driver environment variables when elevated, so also register the ICD manifest in the registry
          # The loader expects the registry value NAME to be the path to the ICD json and its data to be a DWORD 0
          powershell.exe -NoProfile -Command "\$p = '${json_abs}'.Replace('/','\\'); foreach (\$root in 'HKLM','HKCU') { \$k = \$root + ':\SOFTWARE\Khronos\Vulkan\Drivers'; New-Item -Path \$k -Force | Out-Null; New-ItemProperty -Path \$k -Name \$p -PropertyType DWord -Value 0 -Force | Out-Null }; Write-Host \"Registered ICD manifest: \$p\"" || echo "Failed to register ICD manifest in registry"
          echo "Registry read-back:"; powershell.exe -NoProfile -Command "(Get-Item 'HKLM:\SOFTWARE\Khronos\Vulkan\Drivers' -ErrorAction SilentlyContinue).Property"
        fi
        rm -rf ${mesa_dir}
      else
        echo "7z not found, cannot deploy Mesa3D software Vulkan driver"
      fi
    else
      echo "Vulkan driver found, skipping Mesa3D software Vulkan deployment"
    fi
  fi
  ;;
esac

# Start application
echo "Starting ${executable}..."
./${executable} $2 $3 $4 &
if ! [ $? -eq 0 ]; then
  exit 2
fi

# Determine process id
pid=$!

echo "Waiting for ${executable} to run"
sleep 10

# Check if app is running
kill -0 ${pid}
if ! [ $? -eq 0 ]; then
  echo "App has shut down."
  exit 2
fi

# Try to close app
echo "Trying to close ${executable}"
kill ${pid}
if ! [ $? -eq 0 ]; then
  echo "Failed to close ${executable}"
  exit 2
fi
sleep 10

# Check if app is closed
echo "Checking if app is closed."
kill -0 ${pid}
if ! [ $? -eq 1 ]; then
  echo "${executable} is still running despite trying to close it."
  exit 2
fi
echo "${executable} successfully closed."


