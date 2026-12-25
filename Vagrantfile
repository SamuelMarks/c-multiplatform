# -*- mode: ruby -*-
# vi: set ft=ruby :
#
# Vagrantfile for c-multiplatform
# Replicates multi-platform builds, tests, and real native OS window OpenGL
# framebuffer screenshot capture (`glReadPixels`) using local QEMU Bento VMs
# (`bento/debian-13` and `bento/windows-11`).

Vagrant.configure("2") do |config|
  # ---------------------------------------------------------------------------
  # 1. Linux (Debian 13 ARM64) - X11 / Wayland + GLX/EGL Native Window Capture
  # ---------------------------------------------------------------------------
  config.vm.define "debian-13", primary: true do |deb|
    deb.vm.box = "bento/debian-13"
    deb.vm.box_check_update = false

    deb.ssh.username = "vagrant"
    deb.ssh.insert_key = false
    deb.ssh.private_key_path = [
      File.expand_path("~/.vagrant.d/insecure_private_keys/vagrant.key.ed25519"),
      File.expand_path("~/.vagrant.d/insecure_private_key")
    ]
    deb.ssh.shell = "/bin/sh"

    deb.vm.provider "qemu" do |qe|
      qe.net_mode = :user
      qe.firmware_format = nil
      bios_candidates = [
        ENV["QEMU_EDK2_CODE"],
        "/opt/homebrew/share/qemu/edk2-aarch64-code.fd",
        "/usr/share/qemu/edk2-aarch64-code.fd",
        "/usr/share/edk2/aarch64/QEMU_EFI.fd"
      ].compact
      bios_path = bios_candidates.find { |path| File.exist?(path) }
      qe.extra_qemu_args = ["-bios", bios_path] if bios_path
      qe.ssh_auto_correct = true
      qe.ssh_port = 50223
      qe.memory = "4G"
      qe.smp = "4"
    end
    deb.vm.usable_port_range = 50200..50299
    deb.vm.allowed_synced_folder_types = [:rsync]

    deb.vm.synced_folder ".", "/vagrant", type: "rsync",
      rsync_exclude: [".git/", "build*/", ".vagrant/", "docs/html/", "docs/latex/", "docs/xml/"]

    deb.vm.provision "shell", inline: <<-SHELL
      set -e
      export DEBIAN_FRONTEND=noninteractive
      apt-get update -qq
      apt-get install -y -qq build-essential cmake git pkg-config libssl-dev libcurl4-openssl-dev libx11-dev libgl1-mesa-dev libwayland-dev libegl1-mesa-dev xvfb openbox fonts-dejavu-core
      cd /vagrant
      rm -rf /tmp/build_linux
      cmake -B /tmp/build_linux -S . -DBUILD_TESTING=OFF -DC_MULTIPLATFORM_BUILD_TOOLS=ON -DC_MULTIPLATFORM_BUILD_EXAMPLES=OFF
      cmake --build /tmp/build_linux --target screenshot_tool --parallel
      mkdir -p /tmp/linux_screenshots
      xvfb-run -a -s "-screen 0 1280x900x24" sh -c "openbox & sleep 1 && /tmp/build_linux/bin/screenshot_tool --output-base /tmp/linux_screenshots --platforms-only --platform-tag linux"
    SHELL
  end

  # ---------------------------------------------------------------------------
  # 2. Windows 11 (ARM64) - Win32 HWND + WGL OpenGL Native Window Capture
  # ---------------------------------------------------------------------------
  config.vm.define "windows-11", autostart: false do |win|
    win.vm.box = "bento/windows-11"
    win.vm.box_version = "0"
    win.vm.box_check_update = false

    win.vm.guest = :windows
    win.vm.communicator = "ssh"

    win.ssh.username = "vagrant"
    win.ssh.insert_key = false
    win.ssh.private_key_path = File.expand_path("~/.vagrant.d/insecure_private_key")
    win.ssh.shell = "powershell"

    win.vm.provider "qemu" do |qe|
      qe.net_mode = :user
      qe.ssh_auto_correct = true
      qe.ssh_port = 50322
      qe.memory = "6G"
      qe.smp = "4"
    end
    win.vm.usable_port_range = 50300..50399

    win.vm.network :forwarded_port, id: "rdp", guest: 3389, host: 3389, disabled: true
    win.vm.network :forwarded_port, id: "winrm", guest: 5985, host: 5985, disabled: true

    win.vm.synced_folder ".", "/vagrant", disabled: true
    win.vm.allowed_synced_folder_types = [:rsync]
  end
end
