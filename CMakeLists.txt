cmake_minimum_required(VERSION 3.21)
project(tir_ps1 LANGUAGES C ASM)
psn00bsdk_add_executable(tir STATIC main.c)
psn00bsdk_add_cd_image(tir_iso TIR iso.xml DEPENDS tir)
