#!/bin/bash
set -Eeuo pipefail
export LD_LIBRARY_PATH="/opt/gcc-14/lib64${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
#  Functional tests for render-aos and render-soa.
# Paths and binaries
# Here we will set the names and paths of the executables to test,
# as well as the directories for tries and output.
cd "$SLURM_SUBMIT_DIR"

ROOT_DIR="$SLURM_SUBMIT_DIR"

CONFIG_PRESET="default"
BUILD_PRESET="gcc-release"

AOS_BIN="${ROOT_DIR}/out/build/${CONFIG_PRESET}/aos/Release/render-aos"
SOA_BIN="${ROOT_DIR}/out/build/${CONFIG_PRESET}/soa/Release/render-soa"

TRIES_DIR="${ROOT_DIR}/tries"
FT_OUT_DIR="${ROOT_DIR}/out/ftest"

mkdir -p "${FT_OUT_DIR}"


# Colored output in our terminal: so that we get a clear vision if the tests have passed or failed.

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

TOTAL_TESTS=0
FAILED_TESTS=0

pass() {
  echo -e "${GREEN}[OK]${NC}   $1"
}

fail() {
  echo -e "${RED}[FAIL]${NC} $1"
  FAILED_TESTS=$((FAILED_TESTS + 1))
}


# Build for tests compilation.

if [[ "${NO_BUILD-0}" != "1" ]]; then
  echo -e "${YELLOW}Configuring project (preset: ${CONFIG_PRESET})...${NC}"
  cmake --preset "${CONFIG_PRESET}"

  echo -e "${YELLOW}Building project (preset: ${BUILD_PRESET})...${NC}"
  cmake --build --preset "${BUILD_PRESET}" --target render-aos render-soa
else
  echo -e "${YELLOW}Skipping build because NO_BUILD=1${NC}"
fi

if [[ ! -x "${AOS_BIN}" || ! -x "${SOA_BIN}" ]]; then
  echo -e "${RED}Error:${NC} Could not find render-aos/render-soa executables."
  echo "Expected:"
  echo "  ${AOS_BIN}"
  echo "  ${SOA_BIN}"
  exit 1
fi


# Helpers        

# Compare two ASCII P3 PPM files using the asked metric
# Returns 0 if MaxDiff < 150 and RMSE < 10, otherwise 1.
compare_ppm() {
  local ref_file="$1"
  local out_file="$2"

  # awk reads both files, keeps the reference pixels in arrays,
  # then compares with the output pixels, and shows if our output is inside the parameters.
  local awk_out
  if ! awk_out=$(awk '
  BEGIN {
    file_idx = 0
    idx_ref = 0
    idx_out = 0
    maxd = 0.0
    se = 0.0
  }

  # Count which file we are in
  FNR == 1 { file_idx++ }

  # --------- First file: reference image ----------
  file_idx == 1 {
    # Skip P3 header lines (we assume fixed 3-line header)
    if (FNR <= 3) next

    # Read pixels as triples (r,g,b)
    for (i = 1; i <= NF; i += 3) {
      idx_ref++
      refR[idx_ref] = $i
      refG[idx_ref] = $(i+1)
      refB[idx_ref] = $(i+2)
    }
    next
  }

  # --------- Second file: output image ------------
  file_idx == 2 {
    if (FNR <= 3) next

    for (i = 1; i <= NF; i += 3) {
      idx_out++
      r2 = $i
      g2 = $(i+1)
      b2 = $(i+2)

      # Absolute channel differences
      dr = refR[idx_out] - r2; if (dr < 0) dr = -dr
      dg = refG[idx_out] - g2; if (dg < 0) dg = -dg
      db = refB[idx_out] - b2; if (db < 0) db = -db

      # Per-pixel discrepancy d_i
      d = (dr + dg + db) / 3.0

      if (d > maxd) maxd = d
      se += d * d
    }
    next
  }

  END {
    if (idx_out <= 0 || idx_out != idx_ref) {
      # Different number of pixels or empty
      printf("ERR 0 0\n")
      exit 2
    }

    n = idx_out + 0.0
    rmse = sqrt(se / n)

    limit_max  = 150.0
    limit_rmse = 10.0

    if (maxd <= limit_max && rmse <= limit_rmse) {
      printf("PASS %.4f %.4f\n", maxd, rmse)
      exit 0
    } else {
      printf("FAIL %.4f %.4f\n", maxd, rmse)
      exit 1
    }
  }
  ' "${ref_file}" "${out_file}"); then
    # awk exit != 0 -> fail: either thresholds or an error.
    local status maxd rmse
    read -r status maxd rmse <<< "${awk_out}"
    if [[ "${status}" == "FAIL" ]]; then
      echo "    -> MaxDiff = ${maxd}, RMSE = ${rmse}"
    else
      echo "    -> Comparison error (bad PPM?): ${awk_out}"
    fi
    return 1
  fi

  # awk exited with 0 -> valid.
  local status maxd rmse
  read -r status maxd rmse <<< "${awk_out}"
  echo "    -> MaxDiff = ${maxd}, RMSE = ${rmse}"
  return 0
}

# Positive test: run exe and compare output with reference.
run_positive_test() {
  local exe="$1"
  local exe_name="$2"
  local cfg="$3"
  local scene="$4"
  local ref="$5"
  local out="$6"
  local label="$7"

  TOTAL_TESTS=$((TOTAL_TESTS + 1)) # Counter of the computed tests.
  #Measure time
  local start end elapsed
  start=$(date +%s.%N)

  if ! "${exe}" "${cfg}" "${scene}" "${out}" >/dev/null 2>&1; then
    fail "${label} (${exe_name} exited with error)"
    return 1
  fi
  #Obtain finish time and time elapsed
  end=$(date +%s.%N)
  elapsed=$(awk -v s="$start" -v e="$end" 'BEGIN { printf "%.3f", e - s }')

  if ! compare_ppm "${ref}" "${out}"; then
    fail "${label} (PPM mismatch: ${out} vs ${ref})"
    return 1
  fi

  pass "${label} (t = ${elapsed}s)"
  return 0
}

# Error test: just check that executable fails.
run_error_test() {
  local exe="$1"
  local exe_name="$2"
  local label="$3"
  shift 3
  local args=("$@")

  TOTAL_TESTS=$((TOTAL_TESTS + 1))

  # Desactivamos 'set -e' temporalmente para poder capturar el código de salida
  set +e
  # Ejecutamos el binario capturando stdout+stderr en "err"
  local err
  err=$("${exe}" "${args[@]}" 2>&1)
  local ret=$?
  # Volvemos a activar 'set -e'
  set -e

  if [[ $ret -eq 0 ]]; then
    fail "${label} (${exe_name} should have failed but returned 0)"
    return 1
  fi

  # Si hay mensaje de error, lo mostramos indentado
  if [[ -n "$err" ]]; then
    echo "    -> Program error message:"
    echo "$err" | sed 's/^/       /'
  fi

  pass "${label}"
  return 0
}



# Positive tests. Here we will check that when introducing the correct parameters, the program works as expected.

echo -e "${YELLOW}Running functional success tests...${NC}"
# We have on the folder tries of our workspace several configuration and scene files, with their expected output images.
# We will run several tests combining these files, and checking that the output images are similar enough to the expected ones.

# Test 1: config1 + scene1. Fisrt image.
CFG1="${TRIES_DIR}/config1.txt"
SCN1="${TRIES_DIR}/scene1.txt"
REF1="${TRIES_DIR}/s1.ppm"

OUT1_AOS="${FT_OUT_DIR}/output_aos1.ppm"
OUT1_SOA="${FT_OUT_DIR}/output_soa1.ppm"

run_positive_test "${AOS_BIN}" "render-aos" "${CFG1}" "${SCN1}" "${REF1}" "${OUT1_AOS}" \
  "Test 1 (AOS) config1 + scene1"

run_positive_test "${SOA_BIN}" "render-soa" "${CFG1}" "${SCN1}" "${REF1}" "${OUT1_SOA}" \
  "Test 1 (SOA) config1 + scene1"

# Test 2: config2 + scene2. Second image.
CFG2="${TRIES_DIR}/config2.txt"
SCN2="${TRIES_DIR}/scene2.txt"
REF2="${TRIES_DIR}/s2.ppm"

OUT2_AOS="${FT_OUT_DIR}/output_aos2.ppm"
OUT2_SOA="${FT_OUT_DIR}/output_soa2.ppm"

run_positive_test "${AOS_BIN}" "render-aos" "${CFG2}" "${SCN2}" "${REF2}" "${OUT2_AOS}" \
  "T2 (AOS) config2 + scene2"

run_positive_test "${SOA_BIN}" "render-soa" "${CFG2}" "${SCN2}" "${REF2}" "${OUT2_SOA}" \
  "T2 (SOA) config2 + scene2"

# Test 3: config3 + scene3. Third image.
CFG3="${TRIES_DIR}/config3.txt"
SCN3="${TRIES_DIR}/scene3.txt"
REF3="${TRIES_DIR}/s3.ppm"

OUT3_AOS="${FT_OUT_DIR}/output_aos3.ppm"
OUT3_SOA="${FT_OUT_DIR}/output_soa3.ppm"

run_positive_test "${AOS_BIN}" "render-aos" "${CFG3}" "${SCN3}" "${REF3}" "${OUT3_AOS}" \
  "T3 (AOS) config3 + scene3"

run_positive_test "${SOA_BIN}" "render-soa" "${CFG3}" "${SCN3}" "${REF3}" "${OUT3_SOA}" \
  "T3 (SOA) config3 + scene3"

# Test 4: config4 + scene4. Fourth image.
CFG4="${TRIES_DIR}/config4.txt"
SCN4="${TRIES_DIR}/scene4.txt"
REF4="${TRIES_DIR}/s4.ppm"

OUT4_AOS="${FT_OUT_DIR}/output_aos4.ppm"
OUT4_SOA="${FT_OUT_DIR}/output_soa4.ppm"

run_positive_test "${AOS_BIN}" "render-aos" "${CFG4}" "${SCN4}" "${REF4}" "${OUT4_AOS}" \
  "T4 (AOS) config4 + scene4"

run_positive_test "${SOA_BIN}" "render-soa" "${CFG4}" "${SCN4}" "${REF4}" "${OUT4_SOA}" \
  "T4 (SOA) config4 + scene4"

# Test 5: config5 + scene5. Fifth image.
CFG5="${TRIES_DIR}/config5.txt"
SCN5="${TRIES_DIR}/scene5.txt"
REF5="${TRIES_DIR}/s5.ppm"

OUT5_AOS="${FT_OUT_DIR}/output_aos5.ppm"
OUT5_SOA="${FT_OUT_DIR}/output_soa5.ppm"

run_positive_test "${AOS_BIN}" "render-aos" "${CFG5}" "${SCN5}" "${REF5}" "${OUT5_AOS}" \
  "T5 (AOS) config5 + scene5"

run_positive_test "${SOA_BIN}" "render-soa" "${CFG5}" "${SCN5}" "${REF5}" "${OUT5_SOA}" \
  "T5 (SOA) config5 + scene5"

# Error tests. Now we will force some bad inputs so that we can see that the correct error handling is done.   
echo -e "${YELLOW}Running functional error-handling tests${NC}"
# Helper to create some input invalid files, for the second part of the error tests.
BAD_DIR="${FT_OUT_DIR}/bad"
mkdir -p "${BAD_DIR}"

# Wrong number of arguments (0,1,2,4):
run_error_test "${AOS_BIN}" "render-aos" "E1 (AOS) zero args"
run_error_test "${SOA_BIN}" "render-soa" "E1 (SOA) zero args"

run_error_test "${AOS_BIN}" "render-aos" "E2 (AOS) one arg" "${CFG2}"
run_error_test "${SOA_BIN}" "render-soa" "E2 (SOA) one arg" "${CFG2}"

run_error_test "${AOS_BIN}" "render-aos" "E3 (AOS) two args" "${CFG2}" "${SCN2}"
run_error_test "${SOA_BIN}" "render-soa" "E3 (SOA) two args" "${CFG2}" "${SCN2}"

run_error_test "${AOS_BIN}" "render-aos" "E4 (AOS) four args" \
  "${CFG2}" "${SCN2}" "${FT_OUT_DIR}/dummy.ppm" "extra"
run_error_test "${SOA_BIN}" "render-soa" "E4 (SOA) four args" \
  "${CFG2}" "${SCN2}" "${FT_OUT_DIR}/dummy.ppm" "extra"


# Wrong configuration files. Here we will create several bad configuration files to test the error handling.
# First test conf. Unknown configuration key.
CFG_BAD1="${BAD_DIR}/cfg_unknown_key.txt"
cat > "${CFG_BAD1}" << EOF
image_xwidth: 500
EOF
# We have added a wrong key "image_xwidth" instead of "image_width".
run_error_test "${AOS_BIN}" "render-aos" "CFG1 unknown config key" "${CFG_BAD1}" "${SCN1}" "${FT_OUT_DIR}/bad1.ppm"
run_error_test "${SOA_BIN}" "render-soa" "CFG1 unknown config key" "${CFG_BAD1}" "${SCN1}" "${FT_OUT_DIR}/bad1.ppm"

# Second test conf. Invalid value type. 
CFG_BAD2="${BAD_DIR}/cfg_invalid_value.txt"
cat > "${CFG_BAD2}" << EOF
gamma: hola
EOF
# Here, we have given a string "hola" instead of a number for the gamma parameter.
run_error_test "${AOS_BIN}" "render-aos" "CFG2 invalid gamma value" "${CFG_BAD2}" "${SCN1}" "${FT_OUT_DIR}/bad2.ppm"
run_error_test "${SOA_BIN}" "render-soa" "CFG2 invalid gamma value" "${CFG_BAD2}" "${SCN1}" "${FT_OUT_DIR}/bad2.ppm"

# Third test conf: Extra data after parameter
CFG_BAD3="${BAD_DIR}/cfg_extra_data.txt"
cat > "${CFG_BAD3}" << EOF
image_width: 800 900
EOF
# Here, we have added an extra number after the image_width parameter, that only expects one.
run_error_test "${AOS_BIN}" "render-aos" "CFG3 extra config data" "${CFG_BAD3}" "${SCN1}" "${FT_OUT_DIR}/bad3.ppm"
run_error_test "${SOA_BIN}" "render-soa" "CFG3 extra config data" "${CFG_BAD3}" "${SCN1}" "${FT_OUT_DIR}/bad3.ppm"

# Fourth test conf: Invalid field_of_view (< 0 or >=180)
CFG_BAD4="${BAD_DIR}/cfg_bad_fov.txt"
cat > "${CFG_BAD4}" << EOF
field_of_view: 200
EOF
# Here, we have added a value out of range for the fov parameter.
run_error_test "${AOS_BIN}" "render-aos" "CFG4 invalid FOV" "${CFG_BAD4}" "${SCN1}" "${FT_OUT_DIR}/bad4.ppm"
run_error_test "${SOA_BIN}" "render-soa" "CFG4 invalid FOV" "${CFG_BAD4}" "${SCN1}" "${FT_OUT_DIR}/bad4.ppm"

# Fifth test conf: Invalid field_of_view (< 0 or >=180)
CFG_BAD5="${BAD_DIR}/cfg_missing_data.txt"
cat > "${CFG_BAD5}" << EOF
aspect_ratio: 10
EOF
# Here, we have added a value less that the aspect ratio is exoecting.
run_error_test "${AOS_BIN}" "render-aos" "CFG5 insufficient parameters" "${CFG_BAD5}" "${SCN1}" "${FT_OUT_DIR}/bad4.ppm"
run_error_test "${SOA_BIN}" "render-soa" "CFG5 insufficient parameters" "${CFG_BAD5}" "${SCN1}" "${FT_OUT_DIR}/bad4.ppm"


# Scene file errors.
# First scene test: Unknown scene entity.
SCN_BAD1="${BAD_DIR}/scn_unknown_entity.txt"
cat > "${SCN_BAD1}" << EOF
triangle: 1 2 3
EOF
# Here, we have added a triangle entity, which is not supported by our renderer.
run_error_test "${AOS_BIN}" "render-aos" "SCN1 unknown scene entity" "${CFG1}" "${SCN_BAD1}" "${FT_OUT_DIR}/bad_scn1.ppm"
run_error_test "${SOA_BIN}" "render-soa" "SCN1 unknown scene entity" "${CFG1}" "${SCN_BAD1}" "${FT_OUT_DIR}/bad_scn1.ppm"

# Second scene test: Invalid sphere parameters (radius not a number)
SCN_BAD2="${BAD_DIR}/scn_invalid_sphere.txt"
cat > "${SCN_BAD2}" << EOF
matte: m1 0.2 0.3 0.4
sphere: 0 0 0 malaga m1
EOF
# Here, we have added a sphere with an invalid radius "malaga" instead of a number.
run_error_test "${AOS_BIN}" "render-aos" "SCN2 invalid sphere params" "${CFG1}" "${SCN_BAD2}" "${FT_OUT_DIR}/bad_scn2.ppm"
run_error_test "${SOA_BIN}" "render-soa" "SCN2 invalid sphere params" "${CFG1}" "${SCN_BAD2}" "${FT_OUT_DIR}/bad_scn2.ppm"

# Third scene test: Repeated material names.
SCN_BAD3="${BAD_DIR}/scn_repeated_material.txt"
cat > "${SCN_BAD3}" << EOF
matte: m1 0.2 0.3 0.4
matte: m1 0.7 0.1 0.2
EOF
# Here, we have added two materials with the same name "m1".
run_error_test "${AOS_BIN}" "render-aos" "SCN3 repeated material" "${CFG1}" "${SCN_BAD3}" "${FT_OUT_DIR}/bad_scn3.ppm"
run_error_test "${SOA_BIN}" "render-soa" "SCN3 repeated material" "${CFG1}" "${SCN_BAD3}" "${FT_OUT_DIR}/bad_scn3.ppm"

# Fourth scene test: Object referencing undefined material.
SCN_BAD4="${BAD_DIR}/scn_undefined_mat.txt"
cat > "${SCN_BAD4}" << EOF
sphere: 0 0 0 1 notdefined
EOF
# Here, we have added a sphere that references a material "notdefined" that was not defined before.
run_error_test "${AOS_BIN}" "render-aos" "SCN4 undefined material ref" "${CFG1}" "${SCN_BAD4}" "${FT_OUT_DIR}/bad_scn4.ppm"
run_error_test "${SOA_BIN}" "render-soa" "SCN4 undefined material ref" "${CFG1}" "${SCN_BAD4}" "${FT_OUT_DIR}/bad_scn4.ppm"

# Fifth scene test: Extra data after sphere definition
SCN_BAD5="${BAD_DIR}/scn_extra_sphere_data.txt"
cat > "${SCN_BAD5}" << EOF
matte: m1 0.2 0.3 0.4
sphere: 0 0 0 1 m1 extra
EOF
# Here, we have added extra data after the sphere definition line.
run_error_test "${AOS_BIN}" "render-aos" "SCN5 extra sphere data" "${CFG1}" "${SCN_BAD5}" "${FT_OUT_DIR}/bad_scn5.ppm"
run_error_test "${SOA_BIN}" "render-soa" "SCN5 extra sphere data" "${CFG1}" "${SCN_BAD5}" "${FT_OUT_DIR}/bad_scn5.ppm"

# Sixth scene test: Insufficient data.
SCN_BAD6="${BAD_DIR}/scn_extra_sphere_data.txt"
cat > "${SCN_BAD6}" << EOF
matte: m1 0.2 0.3
sphere: 0 0 0 1 m1
EOF
# Here, we have added extra data after the sphere definition line.
run_error_test "${AOS_BIN}" "render-aos" "SCN6 extra sphere data" "${CFG1}" "${SCN_BAD6}" "${FT_OUT_DIR}/bad_scn6.ppm"
run_error_test "${SOA_BIN}" "render-soa" "SCN6 extra sphere data" "${CFG1}" "${SCN_BAD6}" "${FT_OUT_DIR}/bad_scn6.ppm"


# Summary: final print.

echo
echo "==============================================="
echo " Functional tests finished"
echo " Outputs written on : ${FT_OUT_DIR}"
echo " Total tests        : ${TOTAL_TESTS}"
echo " Failed             : ${FAILED_TESTS}"
echo "==============================================="

if [[ "${FAILED_TESTS}" -ne 0 ]]; then
  exit 1
fi

exit 0
