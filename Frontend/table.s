; ModuleID = 'top'
source_filename = "top"

@table.data = internal global [4 x i64] zeroinitializer
@table = internal global ptr @table.data
@0 = private unnamed_addr constant [26 x i8] c"assert $table[0][0] == $0\00", align 1
@1 = private unnamed_addr constant [26 x i8] c"assert $table[0][0] == $5\00", align 1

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
  br label %__callmain

__callmain:                                       ; preds = %__entrypoint
  call void @app()
  ret void
}

define void @app() {
entry:
  %0 = load ptr, ptr @table, align 8
  %1 = getelementptr [4 x i64], ptr %0, i64 0, i64 0
  %2 = load i64, ptr %1, align 4
  %3 = icmp eq i64 %2, 0
  %4 = sext i1 %3 to i64
  call void @simAssert(i64 %4, i64 5, ptr @0)
  %5 = load ptr, ptr @table, align 8
  %6 = getelementptr [4 x i64], ptr %5, i64 0, i64 0
  store i64 5, ptr %6, align 4
  %7 = load ptr, ptr @table, align 8
  %8 = getelementptr [4 x i64], ptr %7, i64 0, i64 0
  %9 = load i64, ptr %8, align 4
  %10 = icmp eq i64 %9, 5
  %11 = sext i1 %10 to i64
  call void @simAssert(i64 %11, i64 7, ptr @1)
  ret void
}
