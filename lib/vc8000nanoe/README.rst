STM32N6 VC8000NanoE hardware video encoder library
##################################################

Origin:
   ST Microelectronics
   https://github.com/STMicroelectronics/STM32CubeN6/tree/main/Middlewares/Third_Party/VideoEncoder

Status:
   version v1.2.0

Purpose:
   This library is used on STM32N6 series to enable H264 hardware video decoding.

Description:
   This library is using the following files extracted from the STM32CubeN6 package:
 inc/basetype.h
 inc/encInputLineBuffer.h
 inc/enccommon.h
 inc/encswhwregisters.h
 inc/ewl.h
 inc/h264encapi.h
 inc/h264encapi_ext.h
 inc/jpegencapi.h
 inc/reg_enum_v7.h
 inc/reg_offset_v7.h
 inc/reg_table_v7.h
 source/common/encInputLineBuffer.c
 source/common/encasiccontroller.c
 source/common/encasiccontroller.h
 source/common/encasiccontroller_v2.c
 source/common/enccfg.h
 source/common/encpreprocess.c
 source/common/encpreprocess.h
 source/common/encswhwregisters.c
 source/h264/H264Cabac.c
 source/h264/H264Cabac.h
 source/h264/H264CabacContext.h
 source/h264/H264CodeFrame.c
 source/h264/H264CodeFrame.h
 source/h264/H264Denoise.c
 source/h264/H264Denoise.h
 source/h264/H264EncApi.c
 source/h264/H264Init.c
 source/h264/H264Init.h
 source/h264/H264Instance.h
 source/h264/H264Mad.c
 source/h264/H264Mad.h
 source/h264/H264NalUnit.c
 source/h264/H264NalUnit.h
 source/h264/H264PictureBuffer.c
 source/h264/H264PictureBuffer.h
 source/h264/H264PictureParameterSet.c
 source/h264/H264PictureParameterSet.h
 source/h264/H264PutBits.c
 source/h264/H264PutBits.h
 source/h264/H264RateControl.c
 source/h264/H264RateControl.h
 source/h264/H264Sei.c
 source/h264/H264Sei.h
 source/h264/H264SequenceParameterSet.c
 source/h264/H264SequenceParameterSet.h
 source/h264/H264Slice.c
 source/h264/H264Slice.h
 source/h264/H264TestId.c
 source/h264/H264TestId.h
 source/h264/h264encapi_ext.c

Patch List:

	* Changes from the official delivery:
	- Added colourDescription, colourPrimaries, transferCharacteristics
	  and matrixCoefficients to H264EncCodingCtrl, written in the SPS VUI
	  as the colour description (ITU-T H.264 Tables E-3 to E-5):
	  Impacted files: inc/h264encapi.h, source/h264/H264EncApi.c,
	  source/h264/H264SequenceParameterSet.c,
	  source/h264/H264SequenceParameterSet.h

Maintained-by:
   External

License:
   BSD-3-Clause

License Link:
   opensource.org/licenses/BSD-3-Clause
