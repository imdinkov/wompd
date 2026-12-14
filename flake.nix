# Copyright (C) 2026 Ivan Dinkov
# SPDX-License-Identifier: GPL-3.0-only

{
	description = "WOMPD C development environment";

	inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-unstable";

	outputs = { self, nixpkgs }:
		let
			system = "x86_64-linux";
			pkgs = import nixpkgs { inherit system; };
		in
		{
			devShells.${system}.default = pkgs.mkShell.override { stdenv = pkgs.clangStdenv; } {
				packages = with pkgs; [
					llvmPackages_latest.clang-tools
					llvmPackages_latest.lldb

					gnumake
					pkg-config
					bear

					git

					pipewire
					ffmpeg-full
				];
			};
		};
}
