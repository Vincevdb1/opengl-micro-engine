{
  description = "OpenGL micro engine";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };

      # Libraries needed at run time for OpenGL and GLFW
      runtimeLibs = with pkgs; [
        libGL
        libxkbcommon
        wayland
        libx11
        libxcursor
        libxinerama
        libxrandr
        libxi
      ];
    in
    {
      packages.${system}.default = pkgs.stdenv.mkDerivation {
        pname = "rollercoaster";
        version = "0.1.0";
        src = self;
        nativeBuildInputs = with pkgs; [ cmake ninja pkg-config ];
        buildInputs = with pkgs; [ glfw3 glm libGL ];
      };

      devShells.${system}.default = pkgs.mkShell {
        name = "opengl-micro-engine";

        buildInputs = with pkgs; [
          cmake
          ninja
          gcc
          pkg-config
          glfw3
          glm
          libGL
          libx11
          clang-tools
          emscripten
        ];

        GLM_INCLUDE_DIR = "${pkgs.glm}/include";

        shellHook = ''
          # This allows the compiled binary to find the graphics drivers
          export LD_LIBRARY_PATH="${pkgs.lib.makeLibraryPath runtimeLibs}:$LD_LIBRARY_PATH"

          # On WSL, use the D3D12 Mesa driver (GPU passthrough) instead of llvmpipe
          if [ -e /dev/dxg ] && [ -d /usr/lib/wsl/lib ]; then
            export LD_LIBRARY_PATH="/usr/lib/wsl/lib:$LD_LIBRARY_PATH"
            export GALLIUM_DRIVER=d3d12
          fi

          # Emscripten needs a writable cache; the one in the Nix store is read-only.
          export EM_CACHE="''${XDG_CACHE_HOME:-$HOME/.cache}/emscripten-${pkgs.emscripten.version}"
          if [ ! -d "$EM_CACHE" ]; then
            mkdir -p "$EM_CACHE"
            cp -r ${pkgs.emscripten}/share/emscripten/cache/. "$EM_CACHE"/
            chmod -R u+w "$EM_CACHE"
          fi
        '';
      };
    };
}
