; ModuleID = 'top'
source_filename = "top"

@0 = internal global double 0.000000e+00
@1 = internal global double 0.000000e+00
@2 = internal global double 0.000000e+00
@3 = internal global double 0.000000e+00
@4 = internal global i64 0
@5 = internal global i64 0

declare float @simCalcSinus(float)

declare void @simPutPixel(i32, i32, i32)

declare void @simFlush()

declare i32 @simHasClick()

declare i32 @simGetClick()

declare i32 @simHasScroll()

declare i32 @simGetScroll()

declare void @simAssert(i64, i64, ptr)

define void @__entrypoint() {
__entrypoint:
  store double 1.000000e-01, ptr @0, align 8
  store double 5.000000e-02, ptr @1, align 8
  store double 3.000000e+00, ptr @2, align 8
  store double 5.000000e-01, ptr @3, align 8
  store i64 512, ptr @4, align 4
  store i64 512, ptr @5, align 4
  br label %__callmain

__callmain:                                       ; preds = %__entrypoint
  call void @app()
  ret void
}

define void @app() {
entry:
  %0 = alloca [262144 x double], align 8
  %1 = alloca [262144 x double], align 8
  %2 = load i64, ptr @4, align 4
  %3 = sdiv i64 %2, 2
  %4 = load i64, ptr @4, align 4
  %5 = sdiv i64 %4, 2
  %6 = load double, ptr @3, align 8
  br label %initGrids

initGrids:                                        ; preds = %entry
  br label %loopX

mainLoop:                                         ; preds = %updateT, %loopXend
  %.033 = phi double [ %6, %loopXend ], [ %.3, %updateT ]
  %.032 = phi double [ 0.000000e+00, %loopXend ], [ %31, %updateT ]
  %.029 = phi i64 [ %5, %loopXend ], [ %.231, %updateT ]
  %.028 = phi i64 [ %3, %loopXend ], [ %.2, %updateT ]
  %.027 = phi ptr [ %0, %loopXend ], [ %.0, %updateT ]
  %.0 = phi ptr [ %1, %loopXend ], [ %.027, %updateT ]
  br label %emulationStep

loopX:                                            ; preds = %loopYend, %initGrids
  %.036 = phi i64 [ 0, %initGrids ], [ %15, %loopYend ]
  %7 = load i64, ptr @4, align 4
  %8 = icmp sge i64 %.036, %7
  %9 = zext i1 %8 to i64
  %10 = icmp ne i64 %9, 0
  br i1 %10, label %then, label %after

loopXend:                                         ; preds = %then
  br label %mainLoop

loopY:                                            ; preds = %after2, %after
  %.039 = phi i64 [ 0, %after ], [ %22, %after2 ]
  %11 = load i64, ptr @5, align 4
  %12 = icmp sge i64 %.039, %11
  %13 = zext i1 %12 to i64
  %14 = icmp ne i64 %13, 0
  br i1 %14, label %then1, label %after2

loopYend:                                         ; preds = %then1
  %15 = add i64 %.036, 1
  br label %loopX

then:                                             ; preds = %loopX
  br label %loopXend

after:                                            ; preds = %loopX
  br label %loopY

then1:                                            ; preds = %loopY
  br label %loopYend

after2:                                           ; preds = %loopY
  %16 = mul i64 512, %.036
  %17 = add i64 %16, %.039
  %18 = getelementptr [262144 x double], ptr %1, i64 0, i64 %17
  store double 0.000000e+00, ptr %18, align 8
  %19 = mul i64 512, %.036
  %20 = add i64 %19, %.039
  %21 = getelementptr [262144 x double], ptr %0, i64 0, i64 %20
  store double 0.000000e+00, ptr %21, align 8
  %22 = add i64 %.039, 1
  br label %loopY

emulationStep:                                    ; preds = %mainLoop
  %23 = fadd double 1.000000e+00, %.033
  br label %loopX3

drawImage:                                        ; preds = %loopXend4
  br label %loopX11

setSource:                                        ; preds = %loopX_end
  %24 = call i32 @simHasClick()
  %25 = sext i32 %24 to i64
  %26 = icmp ne i64 %25, 0
  br i1 %26, label %then17, label %after20

setReflCoeff:                                     ; preds = %after20
  %27 = call i32 @simHasScroll()
  %28 = sext i32 %27 to i64
  %29 = icmp ne i64 %28, 0
  br i1 %29, label %then21, label %after26

swapGrids:                                        ; preds = %after26
  br label %updateT

updateT:                                          ; preds = %swapGrids
  %30 = load double, ptr @1, align 8
  %31 = fadd double %.032, %30
  br label %mainLoop

loopX3:                                           ; preds = %loopYend6, %emulationStep
  %.040 = phi i64 [ 1, %emulationStep ], [ %213, %loopYend6 ]
  %32 = load i64, ptr @4, align 4
  %33 = sub i64 %32, 1
  %34 = icmp sge i64 %.040, %33
  %35 = zext i1 %34 to i64
  %36 = icmp ne i64 %35, 0
  br i1 %36, label %then7, label %after8

loopXend4:                                        ; preds = %then7
  %37 = getelementptr [262144 x double], ptr %.027, i64 0, i64 0
  %38 = load double, ptr %37, align 8
  %39 = getelementptr [262144 x double], ptr %.0, i64 0, i64 0
  %40 = load double, ptr %39, align 8
  %41 = fmul double 2.000000e+00, %40
  %42 = fsub double %41, %38
  %43 = getelementptr [262144 x double], ptr %.0, i64 0, i64 0
  %44 = load double, ptr %43, align 8
  %45 = fmul double 4.000000e+00, %44
  %46 = getelementptr [262144 x double], ptr %.0, i64 0, i64 512
  %47 = load double, ptr %46, align 8
  %48 = getelementptr [262144 x double], ptr %.0, i64 0, i64 1
  %49 = load double, ptr %48, align 8
  %50 = fadd double %49, %47
  %51 = fmul double %23, %50
  %52 = fsub double %51, %45
  %53 = load double, ptr @0, align 8
  %54 = fmul double %53, %52
  %55 = fadd double %42, %54
  %56 = getelementptr [262144 x double], ptr %.027, i64 0, i64 0
  store double %55, ptr %56, align 8
  %57 = load i64, ptr @4, align 4
  %58 = sub i64 %57, 1
  %59 = mul i64 512, %58
  %60 = add i64 %59, 0
  %61 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %60
  %62 = load double, ptr %61, align 8
  %63 = load i64, ptr @4, align 4
  %64 = sub i64 %63, 1
  %65 = mul i64 512, %64
  %66 = add i64 %65, 0
  %67 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %66
  %68 = load double, ptr %67, align 8
  %69 = fmul double 2.000000e+00, %68
  %70 = fsub double %69, %62
  %71 = load i64, ptr @4, align 4
  %72 = sub i64 %71, 1
  %73 = mul i64 512, %72
  %74 = add i64 %73, 0
  %75 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %74
  %76 = load double, ptr %75, align 8
  %77 = fmul double 4.000000e+00, %76
  %78 = load i64, ptr @4, align 4
  %79 = sub i64 %78, 2
  %80 = mul i64 512, %79
  %81 = add i64 %80, 0
  %82 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %81
  %83 = load double, ptr %82, align 8
  %84 = load i64, ptr @4, align 4
  %85 = sub i64 %84, 1
  %86 = mul i64 512, %85
  %87 = add i64 %86, 1
  %88 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %87
  %89 = load double, ptr %88, align 8
  %90 = fadd double %89, %83
  %91 = fmul double %23, %90
  %92 = fsub double %91, %77
  %93 = load double, ptr @0, align 8
  %94 = fmul double %93, %92
  %95 = fadd double %70, %94
  %96 = load i64, ptr @4, align 4
  %97 = sub i64 %96, 1
  %98 = mul i64 512, %97
  %99 = add i64 %98, 0
  %100 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %99
  store double %95, ptr %100, align 8
  %101 = load i64, ptr @5, align 4
  %102 = sub i64 %101, 1
  %103 = add i64 0, %102
  %104 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %103
  %105 = load double, ptr %104, align 8
  %106 = load i64, ptr @5, align 4
  %107 = sub i64 %106, 1
  %108 = add i64 0, %107
  %109 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %108
  %110 = load double, ptr %109, align 8
  %111 = fmul double 2.000000e+00, %110
  %112 = fsub double %111, %105
  %113 = load i64, ptr @5, align 4
  %114 = sub i64 %113, 1
  %115 = add i64 0, %114
  %116 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %115
  %117 = load double, ptr %116, align 8
  %118 = fmul double 4.000000e+00, %117
  %119 = load i64, ptr @5, align 4
  %120 = sub i64 %119, 1
  %121 = add i64 512, %120
  %122 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %121
  %123 = load double, ptr %122, align 8
  %124 = load i64, ptr @5, align 4
  %125 = sub i64 %124, 2
  %126 = add i64 0, %125
  %127 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %126
  %128 = load double, ptr %127, align 8
  %129 = fadd double %128, %123
  %130 = fmul double %23, %129
  %131 = fsub double %130, %118
  %132 = load double, ptr @0, align 8
  %133 = fmul double %132, %131
  %134 = fadd double %112, %133
  %135 = load i64, ptr @5, align 4
  %136 = sub i64 %135, 1
  %137 = add i64 0, %136
  %138 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %137
  store double %134, ptr %138, align 8
  %139 = load i64, ptr @4, align 4
  %140 = sub i64 %139, 1
  %141 = load i64, ptr @5, align 4
  %142 = sub i64 %141, 1
  %143 = mul i64 512, %140
  %144 = add i64 %143, %142
  %145 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %144
  %146 = load double, ptr %145, align 8
  %147 = load i64, ptr @4, align 4
  %148 = sub i64 %147, 1
  %149 = load i64, ptr @5, align 4
  %150 = sub i64 %149, 1
  %151 = mul i64 512, %148
  %152 = add i64 %151, %150
  %153 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %152
  %154 = load double, ptr %153, align 8
  %155 = fmul double 2.000000e+00, %154
  %156 = fsub double %155, %146
  %157 = load i64, ptr @4, align 4
  %158 = sub i64 %157, 1
  %159 = load i64, ptr @5, align 4
  %160 = sub i64 %159, 1
  %161 = mul i64 512, %158
  %162 = add i64 %161, %160
  %163 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %162
  %164 = load double, ptr %163, align 8
  %165 = fmul double 4.000000e+00, %164
  %166 = load i64, ptr @4, align 4
  %167 = sub i64 %166, 2
  %168 = load i64, ptr @5, align 4
  %169 = sub i64 %168, 1
  %170 = mul i64 512, %167
  %171 = add i64 %170, %169
  %172 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %171
  %173 = load double, ptr %172, align 8
  %174 = load i64, ptr @4, align 4
  %175 = sub i64 %174, 1
  %176 = load i64, ptr @5, align 4
  %177 = sub i64 %176, 2
  %178 = mul i64 512, %175
  %179 = add i64 %178, %177
  %180 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %179
  %181 = load double, ptr %180, align 8
  %182 = fadd double %181, %173
  %183 = fmul double %23, %182
  %184 = fsub double %183, %165
  %185 = load double, ptr @0, align 8
  %186 = fmul double %185, %184
  %187 = fadd double %156, %186
  %188 = load i64, ptr @4, align 4
  %189 = sub i64 %188, 1
  %190 = load i64, ptr @5, align 4
  %191 = sub i64 %190, 1
  %192 = mul i64 512, %189
  %193 = add i64 %192, %191
  %194 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %193
  store double %187, ptr %194, align 8
  %195 = fptrunc double %.032 to float
  %196 = call float @simCalcSinus(float %195)
  %197 = fpext float %196 to double
  %198 = load double, ptr @2, align 8
  %199 = fmul double %197, %198
  %200 = mul i64 512, %.028
  %201 = add i64 %200, %.029
  %202 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %201
  %203 = load double, ptr %202, align 8
  %204 = fadd double %203, %199
  %205 = mul i64 512, %.028
  %206 = add i64 %205, %.029
  %207 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %206
  store double %204, ptr %207, align 8
  br label %drawImage

loopY5:                                           ; preds = %after10, %after8
  %.041 = phi i64 [ 1, %after8 ], [ %431, %after10 ]
  %208 = load i64, ptr @5, align 4
  %209 = sub i64 %208, 1
  %210 = icmp sge i64 %.041, %209
  %211 = zext i1 %210 to i64
  %212 = icmp ne i64 %211, 0
  br i1 %212, label %then9, label %after10

loopYend6:                                        ; preds = %then9
  %213 = add i64 %.040, 1
  br label %loopX3

then7:                                            ; preds = %loopX3
  br label %loopXend4

after8:                                           ; preds = %loopX3
  %214 = mul i64 512, %.040
  %215 = add i64 %214, 0
  %216 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %215
  %217 = load double, ptr %216, align 8
  %218 = mul i64 512, %.040
  %219 = add i64 %218, 0
  %220 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %219
  %221 = load double, ptr %220, align 8
  %222 = fmul double 2.000000e+00, %221
  %223 = fsub double %222, %217
  %224 = mul i64 512, %.040
  %225 = add i64 %224, 0
  %226 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %225
  %227 = load double, ptr %226, align 8
  %228 = fmul double 4.000000e+00, %227
  %229 = mul i64 512, %.040
  %230 = add i64 %229, 1
  %231 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %230
  %232 = load double, ptr %231, align 8
  %233 = fmul double %23, %232
  %234 = sub i64 %.040, 1
  %235 = mul i64 512, %234
  %236 = add i64 %235, 0
  %237 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %236
  %238 = load double, ptr %237, align 8
  %239 = add i64 %.040, 1
  %240 = mul i64 512, %239
  %241 = add i64 %240, 0
  %242 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %241
  %243 = load double, ptr %242, align 8
  %244 = fadd double %243, %238
  %245 = fadd double %244, %233
  %246 = fsub double %245, %228
  %247 = load double, ptr @0, align 8
  %248 = fmul double %247, %246
  %249 = fadd double %223, %248
  %250 = mul i64 512, %.040
  %251 = add i64 %250, 0
  %252 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %251
  store double %249, ptr %252, align 8
  %253 = load i64, ptr @5, align 4
  %254 = sub i64 %253, 1
  %255 = mul i64 512, %.040
  %256 = add i64 %255, %254
  %257 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %256
  %258 = load double, ptr %257, align 8
  %259 = load i64, ptr @5, align 4
  %260 = sub i64 %259, 1
  %261 = mul i64 512, %.040
  %262 = add i64 %261, %260
  %263 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %262
  %264 = load double, ptr %263, align 8
  %265 = fmul double 2.000000e+00, %264
  %266 = fsub double %265, %258
  %267 = load i64, ptr @5, align 4
  %268 = sub i64 %267, 1
  %269 = mul i64 512, %.040
  %270 = add i64 %269, %268
  %271 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %270
  %272 = load double, ptr %271, align 8
  %273 = fmul double 4.000000e+00, %272
  %274 = load i64, ptr @5, align 4
  %275 = sub i64 %274, 2
  %276 = mul i64 512, %.040
  %277 = add i64 %276, %275
  %278 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %277
  %279 = load double, ptr %278, align 8
  %280 = fmul double %23, %279
  %281 = sub i64 %.040, 1
  %282 = load i64, ptr @5, align 4
  %283 = sub i64 %282, 1
  %284 = mul i64 512, %281
  %285 = add i64 %284, %283
  %286 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %285
  %287 = load double, ptr %286, align 8
  %288 = add i64 %.040, 1
  %289 = load i64, ptr @5, align 4
  %290 = sub i64 %289, 1
  %291 = mul i64 512, %288
  %292 = add i64 %291, %290
  %293 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %292
  %294 = load double, ptr %293, align 8
  %295 = fadd double %294, %287
  %296 = fadd double %295, %280
  %297 = fsub double %296, %273
  %298 = load double, ptr @0, align 8
  %299 = fmul double %298, %297
  %300 = fadd double %266, %299
  %301 = load i64, ptr @5, align 4
  %302 = sub i64 %301, 1
  %303 = mul i64 512, %.040
  %304 = add i64 %303, %302
  %305 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %304
  store double %300, ptr %305, align 8
  br label %loopY5

then9:                                            ; preds = %loopY5
  br label %loopYend6

after10:                                          ; preds = %loopY5
  %306 = add i64 0, %.041
  %307 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %306
  %308 = load double, ptr %307, align 8
  %309 = add i64 0, %.041
  %310 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %309
  %311 = load double, ptr %310, align 8
  %312 = fmul double 2.000000e+00, %311
  %313 = fsub double %312, %308
  %314 = add i64 0, %.041
  %315 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %314
  %316 = load double, ptr %315, align 8
  %317 = fmul double 4.000000e+00, %316
  %318 = add i64 512, %.041
  %319 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %318
  %320 = load double, ptr %319, align 8
  %321 = fmul double %23, %320
  %322 = sub i64 %.041, 1
  %323 = add i64 0, %322
  %324 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %323
  %325 = load double, ptr %324, align 8
  %326 = add i64 %.041, 1
  %327 = add i64 0, %326
  %328 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %327
  %329 = load double, ptr %328, align 8
  %330 = fadd double %329, %325
  %331 = fadd double %330, %321
  %332 = fsub double %331, %317
  %333 = load double, ptr @0, align 8
  %334 = fmul double %333, %332
  %335 = fadd double %313, %334
  %336 = add i64 0, %.041
  %337 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %336
  store double %335, ptr %337, align 8
  %338 = load i64, ptr @4, align 4
  %339 = sub i64 %338, 1
  %340 = mul i64 512, %339
  %341 = add i64 %340, %.041
  %342 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %341
  %343 = load double, ptr %342, align 8
  %344 = load i64, ptr @4, align 4
  %345 = sub i64 %344, 1
  %346 = mul i64 512, %345
  %347 = add i64 %346, %.041
  %348 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %347
  %349 = load double, ptr %348, align 8
  %350 = fmul double 2.000000e+00, %349
  %351 = fsub double %350, %343
  %352 = load i64, ptr @4, align 4
  %353 = sub i64 %352, 1
  %354 = mul i64 512, %353
  %355 = add i64 %354, %.041
  %356 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %355
  %357 = load double, ptr %356, align 8
  %358 = fmul double 4.000000e+00, %357
  %359 = load i64, ptr @4, align 4
  %360 = sub i64 %359, 2
  %361 = mul i64 512, %360
  %362 = add i64 %361, %.041
  %363 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %362
  %364 = load double, ptr %363, align 8
  %365 = fmul double %23, %364
  %366 = load i64, ptr @4, align 4
  %367 = sub i64 %366, 1
  %368 = sub i64 %.041, 1
  %369 = mul i64 512, %367
  %370 = add i64 %369, %368
  %371 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %370
  %372 = load double, ptr %371, align 8
  %373 = load i64, ptr @4, align 4
  %374 = sub i64 %373, 1
  %375 = add i64 %.041, 1
  %376 = mul i64 512, %374
  %377 = add i64 %376, %375
  %378 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %377
  %379 = load double, ptr %378, align 8
  %380 = fadd double %379, %372
  %381 = fadd double %380, %365
  %382 = fsub double %381, %358
  %383 = load double, ptr @0, align 8
  %384 = fmul double %383, %382
  %385 = fadd double %351, %384
  %386 = load i64, ptr @4, align 4
  %387 = sub i64 %386, 1
  %388 = mul i64 512, %387
  %389 = add i64 %388, %.041
  %390 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %389
  store double %385, ptr %390, align 8
  %391 = add i64 %.040, 1
  %392 = sub i64 %.040, 1
  %393 = add i64 %.041, 1
  %394 = sub i64 %.041, 1
  %395 = mul i64 512, %.040
  %396 = add i64 %395, %.041
  %397 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %396
  %398 = load double, ptr %397, align 8
  %399 = mul i64 512, %.040
  %400 = add i64 %399, %.041
  %401 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %400
  %402 = load double, ptr %401, align 8
  %403 = mul i64 512, %391
  %404 = add i64 %403, %.041
  %405 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %404
  %406 = load double, ptr %405, align 8
  %407 = mul i64 512, %392
  %408 = add i64 %407, %.041
  %409 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %408
  %410 = load double, ptr %409, align 8
  %411 = mul i64 512, %.040
  %412 = add i64 %411, %393
  %413 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %412
  %414 = load double, ptr %413, align 8
  %415 = mul i64 512, %.040
  %416 = add i64 %415, %394
  %417 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %416
  %418 = load double, ptr %417, align 8
  %419 = fmul double 2.000000e+00, %398
  %420 = fsub double %419, %402
  %421 = fadd double %406, %410
  %422 = fadd double %421, %414
  %423 = fadd double %422, %418
  %424 = fmul double 4.000000e+00, %398
  %425 = fsub double %423, %424
  %426 = fmul double 1.000000e-01, %425
  %427 = fadd double %420, %426
  %428 = mul i64 512, %.040
  %429 = add i64 %428, %.041
  %430 = getelementptr [262144 x double], ptr %.027, i64 0, i64 %429
  store double %427, ptr %430, align 8
  %431 = add i64 %.041, 1
  br label %loopY5

loopX11:                                          ; preds = %loopY_end, %drawImage
  %.038 = phi i64 [ 0, %drawImage ], [ %440, %loopY_end ]
  %432 = load i64, ptr @4, align 4
  %433 = icmp sge i64 %.038, %432
  %434 = zext i1 %433 to i64
  %435 = icmp ne i64 %434, 0
  br i1 %435, label %then13, label %after14

loopX_end:                                        ; preds = %then13
  call void @simFlush()
  br label %setSource

loopY12:                                          ; preds = %after16, %after14
  %.037 = phi i64 [ 0, %after14 ], [ %462, %after16 ]
  %436 = load i64, ptr @5, align 4
  %437 = icmp sge i64 %.037, %436
  %438 = zext i1 %437 to i64
  %439 = icmp ne i64 %438, 0
  br i1 %439, label %then15, label %after16

loopY_end:                                        ; preds = %then15
  %440 = add i64 %.038, 1
  br label %loopX11

then13:                                           ; preds = %loopX11
  br label %loopX_end

after14:                                          ; preds = %loopX11
  br label %loopY12

then15:                                           ; preds = %loopY12
  br label %loopY_end

after16:                                          ; preds = %loopY12
  %441 = mul i64 512, %.038
  %442 = add i64 %441, %.037
  %443 = getelementptr [262144 x double], ptr %.0, i64 0, i64 %442
  %444 = load double, ptr %443, align 8
  %445 = fcmp ogt double %444, 1.000000e+01
  %446 = select i1 %445, double 1.000000e+01, double %444
  %447 = fcmp olt double %446, -1.000000e+01
  %448 = select i1 %447, double -1.000000e+01, double %446
  %449 = fadd double %448, 1.000000e+01
  %450 = fdiv double %449, 2.000000e+01
  %451 = fmul double %450, 2.550000e+02
  %452 = fptosi double %451 to i64
  %453 = and i64 %452, 255
  %454 = shl i64 %453, 16
  %455 = shl i64 %453, 8
  %456 = or i64 %454, %455
  %457 = or i64 %453, 4278190080
  %458 = or i64 %456, %457
  %459 = trunc i64 %.038 to i32
  %460 = trunc i64 %.037 to i32
  %461 = trunc i64 %458 to i32
  call void @simPutPixel(i32 %459, i32 %460, i32 %461)
  %462 = add i64 %.037, 1
  br label %loopY12

then17:                                           ; preds = %setSource
  %463 = call i32 @simGetClick()
  %464 = and i32 %463, 65535
  %465 = lshr i32 %463, 16
  %466 = trunc i32 %464 to i16
  %467 = zext i16 %466 to i64
  %468 = trunc i32 %465 to i16
  %469 = zext i16 %468 to i64
  %470 = load i64, ptr @5, align 4
  %471 = icmp slt i64 %467, %470
  %472 = zext i1 %471 to i64
  %473 = icmp sge i64 %467, 0
  %474 = zext i1 %473 to i64
  %475 = load i64, ptr @4, align 4
  %476 = icmp slt i64 %469, %475
  %477 = zext i1 %476 to i64
  %478 = icmp sge i64 %469, 0
  %479 = zext i1 %478 to i64
  %480 = icmp ne i64 %477, 0
  %481 = icmp ne i64 %479, 0
  %482 = and i1 %481, %480
  %483 = zext i1 %482 to i64
  %484 = icmp ne i64 %474, 0
  %485 = icmp ne i64 %483, 0
  %486 = and i1 %485, %484
  %487 = zext i1 %486 to i64
  %488 = icmp ne i64 %472, 0
  %489 = icmp ne i64 %487, 0
  %490 = and i1 %489, %488
  %491 = zext i1 %490 to i64
  %492 = icmp ne i64 %491, 0
  br i1 %492, label %then18, label %after19

then18:                                           ; preds = %then17
  br label %after19

after19:                                          ; preds = %then18, %then17
  %.130 = phi i64 [ %467, %then18 ], [ %.029, %then17 ]
  %.1 = phi i64 [ %469, %then18 ], [ %.028, %then17 ]
  br label %after20

after20:                                          ; preds = %after19, %setSource
  %.231 = phi i64 [ %.130, %after19 ], [ %.029, %setSource ]
  %.2 = phi i64 [ %.1, %after19 ], [ %.028, %setSource ]
  br label %setReflCoeff

then21:                                           ; preds = %setReflCoeff
  %493 = call i32 @simGetScroll()
  %494 = sext i32 %493 to i64
  %495 = sitofp i64 %494 to double
  %496 = fdiv double %495, 1.000000e+02
  %497 = fadd double %.033, %496
  %498 = fcmp oge double %497, 1.000000e+00
  %499 = zext i1 %498 to i64
  %500 = icmp ne i64 %499, 0
  br i1 %500, label %then22, label %after23

then22:                                           ; preds = %then21
  br label %after23

after23:                                          ; preds = %then22, %then21
  %.134 = phi double [ 1.000000e+00, %then22 ], [ %497, %then21 ]
  %501 = fcmp olt double %.134, 0.000000e+00
  %502 = zext i1 %501 to i64
  %503 = icmp ne i64 %502, 0
  br i1 %503, label %then24, label %after25

then24:                                           ; preds = %after23
  br label %after25

after25:                                          ; preds = %then24, %after23
  %.235 = phi double [ 0.000000e+00, %then24 ], [ %.134, %after23 ]
  br label %after26

after26:                                          ; preds = %after25, %setReflCoeff
  %.3 = phi double [ %.235, %after25 ], [ %.033, %setReflCoeff ]
  br label %swapGrids
}
