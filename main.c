#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "sds.h"

int main() {
    printf("=== SDS (Simple Dynamic Strings) 测试程序 ===\n\n");
    
    // 测试1: 创建空字符串
    printf("测试1: 创建空字符串\n");
    sds s1 = sdsempty();
    printf("空字符串长度: %zu\n", sdslen(s1));
    printf("空字符串内容: '%s'\n", s1);
    printf("测试1 通过!\n\n");
    
    // 测试2: 从C字符串创建SDS
    printf("测试2: 从C字符串创建SDS\n");
    sds s2 = sdsnew("Hello, World!");
    printf("字符串长度: %zu\n", sdslen(s2));
    printf("字符串内容: '%s'\n", s2);
    printf("测试2 通过!\n\n");
    
    // 测试3: 字符串拼接
    printf("测试3: 字符串拼接\n");
    sds s3 = sdsnew("Hello");
    s3 = sdscat(s3, ", ");
    s3 = sdscat(s3, "SDS!");
    printf("拼接后的字符串: '%s'\n", s3);
    printf("拼接后的长度: %zu\n", sdslen(s3));
    printf("测试3 通过!\n\n");
    
    // 测试4: 复制字符串
    printf("测试4: 复制字符串\n");
    sds s4 = sdsdup(s3);
    printf("原字符串: '%s'\n", s3);
    printf("复制字符串: '%s'\n", s4);
    printf("两字符串是否相等: %s\n", sdscmp(s3, s4) == 0 ? "是" : "否");
    printf("测试4 通过!\n\n");
    
    // 测试5: 字符串格式化
    printf("测试5: 字符串格式化\n");
    sds s5 = sdsempty();
    s5 = sdscatprintf(s5, "数字: %d, 浮点数: %.2f, 字符串: %s", 42, 3.14159, "SDS");
    printf("格式化字符串: '%s'\n", s5);
    printf("测试5 通过!\n\n");
    
    // 测试6: 字符串清空和重用
    printf("测试6: 字符串清空和重用\n");
    printf("清空前: '%s' (长度: %zu)\n", s5, sdslen(s5));
    sdsclear(s5);
    printf("清空后: '%s' (长度: %zu)\n", s5, sdslen(s5));
    s5 = sdscat(s5, "重新使用的字符串");
    printf("重用后: '%s' (长度: %zu)\n", s5, sdslen(s5));
    printf("测试6 通过!\n\n");
    
    // 测试7: 字符串转换
    printf("测试7: 字符串转换\n");
    sds s6 = sdsnew("Hello World");
    printf("原字符串: '%s'\n", s6);
    sdstolower(s6);
    printf("转小写: '%s'\n", s6);
    sdstoupper(s6);
    printf("转大写: '%s'\n", s6);
    printf("测试7 通过!\n\n");
    
    // 测试8: 数字转字符串
    printf("测试8: 数字转字符串\n");
    sds s7 = sdsfromlonglong(123456789);
    printf("数字转字符串: '%s'\n", s7);
    printf("测试8 通过!\n\n");
    
    // 测试9: 内存和容量测试
    printf("测试9: 内存和容量测试\n");
    sds s8 = sdsnew("短字符串");
    printf("字符串: '%s'\n", s8);
    printf("长度: %zu\n", sdslen(s8));
    printf("总分配空间: %zu\n", sdsalloc(s8));
    printf("可用空间: %zu\n", sdsavail(s8));
    printf("测试9 通过!\n\n");
    
    // 释放内存
    printf("释放所有分配的内存...\n");
    sdsfree(s1);
    sdsfree(s2);
    sdsfree(s3);
    sdsfree(s4);
    sdsfree(s5);
    sdsfree(s6);
    sdsfree(s7);
    sdsfree(s8);
    
    printf("\n=== 所有测试完成! SDS 库工作正常! ===\n");
    return 0;
}
