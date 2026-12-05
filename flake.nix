# Save as flake.nix in the root of BenoitP1403/RPN
# Run: git add -N flake.nix && nix build -L
# Output: ./result/*.g1a
{
  description = "Casio NPI (RPN) add-in with fxSDK + gint toolchain";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    fxsdk = {
      url = "git+https://git.planet-casio.com/Lephenixnoir/fxsdk.git";
      flake = false;
    };
    openlibm = {
      url = "git+https://git.planet-casio.com/Lephenixnoir/OpenLibm.git";
      flake = false;
    };
    fxlibc = {
      url = "git+https://git.planet-casio.com/Vhex-Kernel-Core/fxlibc.git";
      flake = false;
    };
    gint = {
      url = "git+https://git.planet-casio.com/Lephenixnoir/gint.git";
      flake = false;
    };
  };

  outputs =
    {
      self,
      nixpkgs,
      fxsdk,
      openlibm,
      fxlibc,
      gint,
    }:
    let
      systems = [
        "x86_64-linux"
        "aarch64-linux"
      ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
    in
    {
      packages = forAllSystems (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          py = pkgs.python3.withPackages (ps: [ ps.pillow ]);
        in
        rec {
          sh-elf-toolchain = pkgs.stdenv.mkDerivation {
            pname = "sh-elf-toolchain";
            version = "git";
            dontUnpack = true;
            hardeningDisable = [ "all" ];

            nativeBuildInputs = with pkgs; [
              gnumake
              bison
              flex
              texinfo
            ];

            buildInputs = with pkgs; [
              gmp
              mpfr
              libmpc
              isl
              zlib
            ];

            buildPhase = ''
              runHook preBuild
              mkdir -p work $out
              cd work

              # 1. Build and install sh-elf-binutils
              tar xf ${pkgs.binutils-unwrapped.src}
              mkdir build-binutils
              (
                cd build-binutils
                ../binutils-*/configure \
                  --target=sh3eb-elf \
                  --prefix=$out \
                  --with-multilib-list=m3,m4-nofpu \
                  --disable-nls \
                  --program-prefix=sh-elf-
                make -j$NIX_BUILD_CORES
                make install
              )
              export PATH="$out/bin:$PATH"

              # 2. Build and install sh-elf-gcc (C + libgcc)
              tar xf ${pkgs.gcc-unwrapped.src}
              mkdir build-gcc
              (
                cd build-gcc
                ../gcc-*/configure \
                  --target=sh3eb-elf \
                  --prefix=$out \
                  --with-multilib-list=m3,m4-nofpu \
                  --enable-languages=c \
                  --without-headers \
                  --with-newlib \
                  --disable-nls \
                  --program-prefix=sh-elf-
                make -j$NIX_BUILD_CORES all-gcc all-target-libgcc
                make install-gcc install-target-libgcc
              )

              runHook postBuild
            '';

            dontInstall = true;
          };

          fxsdk-toolchain = pkgs.stdenv.mkDerivation {
            pname = "fxsdk-toolchain";
            version = "git";
            dontUnpack = true;
            dontUseCmakeConfigure = true;
            hardeningDisable = [ "all" ];

            nativeBuildInputs = with pkgs; [
              cmake
              pkg-config
              gnumake
              py
            ];

            buildInputs = with pkgs; [
              libpng
              libusb1
              SDL2
              ncurses
            ];

            buildPhase = ''
              runHook preBuild
              mkdir -p work $out
              cp -r ${sh-elf-toolchain}/. $out/
              chmod -R u+w $out
              cd work

              # 1. Build and install fxSDK
              cp -r ${fxsdk} fxsdk
              chmod -R u+w fxsdk
              cmake -S fxsdk -B build-fxsdk \
                -DCMAKE_INSTALL_PREFIX=$out \
                -DFXLINK_DISABLE_UDISKS2=1
              cmake --build build-fxsdk -j$NIX_BUILD_CORES
              cmake --install build-fxsdk
              patchShebangs $out/bin $out/share/fxsdk/scripts

              export PATH="$out/bin:$PATH"

              # 2. Build and install OpenLibm for SuperH
              cp -r ${openlibm} openlibm
              chmod -R u+w openlibm
              (
                cd openlibm
                make -j$NIX_BUILD_CORES \
                  USEGCC=1 \
                  TOOLPREFIX=sh-elf- \
                  CC=sh-elf-gcc \
                  AR=sh-elf-ar \
                  libdir="$out/sh3eb-elf/lib" \
                  includedir="$out/sh3eb-elf/include" \
                  install-static install-headers
              )
              cp -r "$out/sh3eb-elf/include/openlibm/." "$out/sh3eb-elf/include/"
              ln -sf libopenlibm.a "$out/sh3eb-elf/lib/libm.a"

              # 3. Build and install fxlibc
              cp -r ${fxlibc} fxlibc
              chmod -R u+w fxlibc
              (
                cd fxlibc
                cmake -B build-fxlibc \
                  -DFXLIBC_TARGET=gint \
                  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-sh.cmake \
                  -DCMAKE_INSTALL_PREFIX="$out/sh3eb-elf"
                cmake --build build-fxlibc -j$NIX_BUILD_CORES
                cmake --install build-fxlibc
              )

              # 4. Build and install gint (fx-9860G target)
              cp -r ${gint} gint
              chmod -R u+w gint
              (
                cd gint
                fxsdk build-fx install
              )

              # Expose gint libs, headers, and linker scripts to sh-elf-gcc
              cp -r "$out/share/fxsdk/sysroot/sh3eb-elf/." "$out/sh3eb-elf/"

              runHook postBuild
            '';

            dontInstall = true;
          };

          rpn = pkgs.stdenv.mkDerivation {
            pname = "casio-npi-rpn";
            version = "git";
            src = ./.;
            dontUseCmakeConfigure = true;

            nativeBuildInputs = [
              fxsdk-toolchain
              pkgs.cmake
              pkgs.gnumake
              py
            ];

            postPatch = ''
              sed -i 's/project(\([^)]*\))/project(\1 LANGUAGES C)/' CMakeLists.txt
            '';

            buildPhase = ''
              runHook preBuild
              fxsdk build-fx
              runHook postBuild
            '';

            installPhase = ''
              runHook preInstall
              mkdir -p $out
              find . -maxdepth 3 -iname "*.g1a" -exec cp {} $out/ \;
              runHook postInstall
            '';
          };

          default = rpn;
        }
      );

      devShells = forAllSystems (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          toolchain = self.packages.${system}.fxsdk-toolchain;
        in
        {
          default = pkgs.mkShell {
            packages = [
              toolchain
              pkgs.cmake
              pkgs.gnumake
              (pkgs.python3.withPackages (ps: [ ps.pillow ]))
            ];

            shellHook = ''
              GCC_INC="$(sh-elf-gcc -print-file-name=include)"
              cat > .clangd <<EOF
              CompileFlags:
                Add:
                  - -DFX9860G
                  - -I${toolchain}/sh3eb-elf/include
                  - -I$GCC_INC
                Remove:
                  - -m3
                  - -mb
                  - -m4-nofpu
                  - -fstrict-volatile-bitfields
              EOF
            '';
          };
        }
      );
    };
}
