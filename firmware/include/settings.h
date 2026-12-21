#pragma once
#if !defined(HEHE_OTA_IMAGE) && __has_include("heheinfo.local.h")
#include "heheinfo.local.h"
#else
#include "config.example.h"
#endif
#ifndef HEHE_DEMO
#define HEHE_DEMO 0
#endif
constexpr char berlin[] = "CET-1CEST,M3.5.0/2,M10.5.0/3";
