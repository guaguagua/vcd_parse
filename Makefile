# SDS (Simple Dynamic Strings) 和 VCD Parser Makefile
# 编译器和标志
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -g
LDFLAGS = 

# SDS 相关文件
SDS_SOURCES = main.c sds.c
SDS_OBJECTS = $(SDS_SOURCES:.c=.o)
SDS_HEADERS = sds.h sdsalloc.h
SDS_TARGET = sds_test

# VCD Parser 相关文件
VCD_SOURCES = vcd_example.c vcd_parse.c sds.c
VCD_OBJECTS = $(VCD_SOURCES:.c=.o)
VCD_HEADERS = vcd_parse.h sds.h sdsalloc.h
VCD_TARGET = vcd_example

# 默认目标 - 编译所有程序
all: $(SDS_TARGET) $(VCD_TARGET)

# 编译SDS测试程序
$(SDS_TARGET): $(SDS_OBJECTS)
	@echo "链接 $(SDS_TARGET)..."
	$(CC) $(SDS_OBJECTS) -o $(SDS_TARGET) $(LDFLAGS)
	@echo "SDS测试程序编译完成！"

# 编译VCD示例程序
$(VCD_TARGET): $(VCD_OBJECTS)
	@echo "链接 $(VCD_TARGET)..."
	$(CC) $(VCD_OBJECTS) -o $(VCD_TARGET) $(LDFLAGS)
	@echo "VCD示例程序编译完成！"

# 分别编译单个程序
sds: $(SDS_TARGET)
vcd: $(VCD_TARGET)

# 编译目标文件
%.o: %.c $(HEADERS)
	@echo "编译 $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# 运行测试
run: $(TARGET)
	@echo "运行 SDS 测试程序..."
	@echo "===================="
	./$(TARGET)

# 调试版本
debug: CFLAGS += -DDEBUG -g3 -O0
debug: clean $(TARGET)
	@echo "调试版本编译完成！"

# 发布版本
release: CFLAGS += -DNDEBUG -O3
release: clean $(TARGET)
	@echo "发布版本编译完成！"

# 清理编译文件
clean:
	@echo "清理编译文件..."
	rm -f $(OBJECTS) $(TARGET) $(TARGET).exe
	@echo "清理完成！"

# 安装（可选）
install: $(TARGET)
	@echo "安装 $(TARGET) 到 /usr/local/bin..."
	cp $(TARGET) /usr/local/bin/
	@echo "安装完成！"

# 创建源码包
dist: clean
	@echo "创建源码包..."
	tar -czf sds_source.tar.gz *.c *.h Makefile README*
	@echo "源码包 sds_source.tar.gz 创建完成！"

# 显示帮助信息
help:
	@echo "SDS (Simple Dynamic Strings) Makefile"
	@echo "======================================"
	@echo "可用目标："
	@echo "  all      - 编译程序 (默认)"
	@echo "  run      - 编译并运行测试程序"
	@echo "  debug    - 编译调试版本"
	@echo "  release  - 编译发布版本"
	@echo "  clean    - 清理编译文件"
	@echo "  install  - 安装程序到系统目录"
	@echo "  dist     - 创建源码包"
	@echo "  help     - 显示此帮助信息"
	@echo ""
	@echo "编译器: $(CC)"
	@echo "编译标志: $(CFLAGS)"

# 检查代码风格（需要安装 clang-format）
format:
	@echo "格式化代码..."
	@if command -v clang-format >/dev/null 2>&1; then \
		clang-format -i *.c *.h; \
		echo "代码格式化完成！"; \
	else \
		echo "警告: clang-format 未安装，跳过代码格式化"; \
	fi

# 内存检查（需要安装 valgrind）
memcheck: $(TARGET)
	@echo "运行内存检查..."
	@if command -v valgrind >/dev/null 2>&1; then \
		valgrind --leak-check=full --show-leak-kinds=all ./$(TARGET); \
	else \
		echo "警告: valgrind 未安装，跳过内存检查"; \
	fi

# 声明伪目标
.PHONY: all run debug release clean install dist help format memcheck

# 依赖关系
main.o: main.c sds.h
sds.o: sds.c sds.h sdsalloc.h
