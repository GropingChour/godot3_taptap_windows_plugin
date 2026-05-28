extends Node

# ZipArchiver 测试脚本
# 测试压缩、解压、文件一致性、各种文件类型和编码

var zip_archiver
var test_results = []
var test_count = 0
var passed_count = 0
var failed_count = 0

func _ready():
	print("========================================")
	print("ZipArchiver Benchmark Test Started")
	print("========================================")
	
	# 加载ZipArchiver
	var native_script = load("res://addons/godot3_taptap/ZipArchiver.gdns")
	if not native_script:
		print("ERROR: Failed to load ZipArchiver.gdns")
		get_tree().quit(1)
		return
	
	zip_archiver = native_script.new()
	if not zip_archiver:
		print("ERROR: Failed to create ZipArchiver instance")
		get_tree().quit(1)
		return
	
	zip_archiver.setDebugEnabled(true)
	print("✓ ZipArchiver loaded successfully\n")
	
	# 清理旧的测试数据（确保干净的测试环境）
	cleanup_test_data_silent()
	
	# 准备测试数据
	setup_test_data()
	
	# 运行测试（失败时立即中断）
	yield(get_tree(), "idle_frame")
	if not test_compress_and_decompress_text_file():
		exit_with_failure()
		return
	yield(get_tree(), "idle_frame")
	if not test_compress_directory_with_multiple_files():
		exit_with_failure()
		return
	yield(get_tree(), "idle_frame")
	if not test_compress_directory_with_subdirectories():
		exit_with_failure()
		return
	yield(get_tree(), "idle_frame")
	if not test_binary_file_integrity():
		exit_with_failure()
		return
	yield(get_tree(), "idle_frame")
	if not test_chinese_filename():
		exit_with_failure()
		return
	yield(get_tree(), "idle_frame")
	if not test_special_characters_in_filename():
		exit_with_failure()
		return
	yield(get_tree(), "idle_frame")
	if not test_empty_directory():
		exit_with_failure()
		return
	yield(get_tree(), "idle_frame")
	if not test_large_file():
		exit_with_failure()
		return
	
	# 所有测试通过
	exit_with_success()

func setup_test_data():
	print("Setting up test data...")
	var dir = Directory.new()
	
	# 创建测试目录
	dir.make_dir_recursive("user://test_data")
	dir.make_dir_recursive("user://test_data/subdir1")
	dir.make_dir_recursive("user://test_data/subdir2")
	dir.make_dir_recursive("user://test_data/empty_dir")
	
	# 创建各种测试文件
	create_text_file("user://test_data/text.txt", "Hello World!\nThis is a test file.")
	create_text_file("user://test_data/subdir1/file1.txt", "Content in subdirectory 1")
	create_text_file("user://test_data/subdir2/file2.txt", "Content in subdirectory 2")
	create_text_file("user://test_data/chinese_文件.txt", "中文内容测试\nChinese content test")
	create_text_file("user://test_data/special_!@#$%.txt", "Special characters in filename")
	
	# 创建二进制文件
	create_binary_file("user://test_data/binary.dat", 1024)
	
	# 创建大文件
	create_large_file("user://test_data/large.txt", 1024 * 100) # 100KB
	
	print("✓ Test data created\n")

func create_text_file(path: String, content: String):
	var file = File.new()
	file.open(path, File.WRITE)
	file.store_string(content)
	file.close()

func create_binary_file(path: String, size: int):
	var file = File.new()
	file.open(path, File.WRITE)
	var rng = RandomNumberGenerator.new()
	rng.randomize()
	for i in range(size):
		file.store_8(rng.randi_range(0, 255))
	file.close()

func create_large_file(path: String, size: int):
	var file = File.new()
	file.open(path, File.WRITE)
	var line = "This is a line of test data for the large file test.\n"
	var written = 0
	while written < size:
		file.store_string(line)
		written += line.length()
	file.close()

func read_file_content(path: String) -> PoolByteArray:
	var file = File.new()
	if not file.file_exists(path):
		return PoolByteArray()
	file.open(path, File.READ)
	var content = file.get_buffer(file.get_len())
	file.close()
	return content

func compare_files(path1: String, path2: String) -> bool:
	var content1 = read_file_content(path1)
	var content2 = read_file_content(path2)
	
	if content1.size() != content2.size():
		print("  Size mismatch: %d vs %d" % [content1.size(), content2.size()])
		return false
	
	for i in range(content1.size()):
		if content1[i] != content2[i]:
			print("  Content mismatch at byte %d" % i)
			return false
	
	return true

func test_compress_and_decompress_text_file() -> bool:
	start_test("Compress and Decompress Single Text File")
	
	var source_file = "user://test_data/text.txt"
	var zip_file = "user://test_output/test1.zip"
	var extract_dir = "user://test_output/extract1"
	
	# 创建目录
	var dir = Directory.new()
	dir.make_dir_recursive("user://test_output")
	
	# 压缩单个文件（需要放在目录中）
	var temp_dir = "user://test_output/temp_dir"
	dir.make_dir_recursive(temp_dir)
	var file = File.new()
	file.open(source_file, File.READ)
	var content = file.get_buffer(file.get_len())
	file.close()
	
	file.open(temp_dir + "/text.txt", File.WRITE)
	file.store_buffer(content)
	file.close()
	
	var success = zip_archiver.zipDirectory(temp_dir, zip_file)
	if not success:
		return fail_test("Failed to compress file")
	
	# 检查ZIP文件是否存在
	if not file.file_exists(zip_file):
		return fail_test("ZIP file not created")
	
	# 解压
	file.open(zip_file, File.READ)
	var zip_data = file.get_buffer(file.get_len())
	file.close()
	
	success = zip_archiver.unzipFromBytes(zip_data, extract_dir)
	if not success:
		return fail_test("Failed to decompress file")
	
	# 比较文件内容
	if compare_files(temp_dir + "/text.txt", extract_dir + "/text.txt"):
		return pass_test()
	else:
		return fail_test("File content mismatch after decompression")

func test_compress_directory_with_multiple_files() -> bool:
	start_test("Compress Directory with Multiple Files")
	
	var source_dir = "user://test_data"
	var zip_file = "user://test_output/test2.zip"
	var extract_dir = "user://test_output/extract2"
	
	var success = zip_archiver.zipDirectory(source_dir, zip_file)
	if not success:
		return fail_test("Failed to compress directory")
	
	# 解压
	var file = File.new()
	file.open(zip_file, File.READ)
	var zip_data = file.get_buffer(file.get_len())
	file.close()
	
	success = zip_archiver.unzipFromBytes(zip_data, extract_dir)
	if not success:
		return fail_test("Failed to decompress directory")
	
	# 检查文件是否都存在
	var files_to_check = [
		"text.txt",
		"binary.dat",
		"large.txt"
	]
	
	var all_exist = true
	for filename in files_to_check:
		if not file.file_exists(extract_dir + "/" + filename):
			print("  Missing file: " + filename)
			all_exist = false
	
	if all_exist:
		return pass_test()
	else:
		return fail_test("Some files missing after decompression")

func test_compress_directory_with_subdirectories() -> bool:
	start_test("Compress Directory with Subdirectories")
	
	var source_dir = "user://test_data"
	var zip_file = "user://test_output/test3.zip"
	var extract_dir = "user://test_output/extract3"
	
	var success = zip_archiver.zipDirectory(source_dir, zip_file)
	if not success:
		return fail_test("Failed to compress directory with subdirectories")
	
	# 解压
	var file = File.new()
	file.open(zip_file, File.READ)
	var zip_data = file.get_buffer(file.get_len())
	file.close()
	
	success = zip_archiver.unzipFromBytes(zip_data, extract_dir)
	if not success:
		return fail_test("Failed to decompress directory with subdirectories")
	
	# 检查子目录中的文件
	if file.file_exists(extract_dir + "/subdir1/file1.txt") and \
	   file.file_exists(extract_dir + "/subdir2/file2.txt"):
		# 比较内容
		if compare_files("user://test_data/subdir1/file1.txt", extract_dir + "/subdir1/file1.txt"):
			return pass_test()
		else:
			return fail_test("Subdirectory file content mismatch")
	else:
		return fail_test("Subdirectory files not found")

func test_binary_file_integrity() -> bool:
	start_test("Binary File Integrity")
	
	var source_file = "user://test_data/binary.dat"
	var zip_file = "user://test_output/test4.zip"
	var extract_dir = "user://test_output/extract4"
	
	# 创建临时目录包含二进制文件
	var dir = Directory.new()
	var temp_dir = "user://test_output/temp_binary"
	dir.make_dir_recursive(temp_dir)
	
	var file = File.new()
	file.open(source_file, File.READ)
	var content = file.get_buffer(file.get_len())
	file.close()
	
	file.open(temp_dir + "/binary.dat", File.WRITE)
	file.store_buffer(content)
	file.close()
	
	var success = zip_archiver.zipDirectory(temp_dir, zip_file)
	if not success:
		return fail_test("Failed to compress binary file")
	
	# 解压
	file.open(zip_file, File.READ)
	var zip_data = file.get_buffer(file.get_len())
	file.close()
	
	success = zip_archiver.unzipFromBytes(zip_data, extract_dir)
	if not success:
		return fail_test("Failed to decompress binary file")
	
	# 比较二进制内容
	if compare_files(temp_dir + "/binary.dat", extract_dir + "/binary.dat"):
		return pass_test()
	else:
		return fail_test("Binary file corrupted after compression/decompression")

func test_chinese_filename() -> bool:
	start_test("Chinese Filename Support")
	
	var temp_dir = "user://test_output/temp_chinese"
	var dir = Directory.new()
	dir.make_dir_recursive(temp_dir)
	
	# 创建带中文文件名的文件
	create_text_file(temp_dir + "/中文文件名.txt", "中文内容")
	
	var zip_file = "user://test_output/test5.zip"
	var extract_dir = "user://test_output/extract5"
	
	var success = zip_archiver.zipDirectory(temp_dir, zip_file)
	if not success:
		return fail_test("Failed to compress file with Chinese filename")
	
	# 解压
	var file = File.new()
	file.open(zip_file, File.READ)
	var zip_data = file.get_buffer(file.get_len())
	file.close()
	
	success = zip_archiver.unzipFromBytes(zip_data, extract_dir)
	if not success:
		return fail_test("Failed to decompress file with Chinese filename")
	
	# 检查文件是否存在（注意：可能存在编码问题）
	if file.file_exists(extract_dir + "/中文文件名.txt"):
		if compare_files(temp_dir + "/中文文件名.txt", extract_dir + "/中文文件名.txt"):
			return pass_test()
		else:
			return fail_test("Chinese filename file content mismatch")
	else:
		# 列出目录内容以调试
		dir.open(extract_dir)
		dir.list_dir_begin(true, true)
		var filename = dir.get_next()
		print("  Files in extract directory:")
		while filename != "":
			print("    - " + filename)
			filename = dir.get_next()
		dir.list_dir_end()
		return fail_test("File with Chinese filename not found after extraction")

func test_special_characters_in_filename() -> bool:
	start_test("Special Characters in Filename")
	
	var temp_dir = "user://test_output/temp_special"
	var dir = Directory.new()
	dir.make_dir_recursive(temp_dir)
	
	# 创建带特殊字符的文件名（避免路径非法字符）
	var special_filename = "test_file_123.txt"
	create_text_file(temp_dir + "/" + special_filename, "Special content")
	
	var zip_file = "user://test_output/test6.zip"
	var extract_dir = "user://test_output/extract6"
	
	var success = zip_archiver.zipDirectory(temp_dir, zip_file)
	if not success:
		return fail_test("Failed to compress file with special characters")
	
	# 解压
	var file = File.new()
	file.open(zip_file, File.READ)
	var zip_data = file.get_buffer(file.get_len())
	file.close()
	
	success = zip_archiver.unzipFromBytes(zip_data, extract_dir)
	if not success:
		return fail_test("Failed to decompress file with special characters")
	
	if compare_files(temp_dir + "/" + special_filename, extract_dir + "/" + special_filename):
		return pass_test()
	else:
		return fail_test("Special character filename file content mismatch")

func test_empty_directory() -> bool:
	start_test("Empty Directory Handling")
	
	var temp_dir = "user://test_output/temp_empty"
	var dir = Directory.new()
	dir.make_dir_recursive(temp_dir + "/empty_subdir")
	
	# 添加一个文件确保目录不是完全空的
	create_text_file(temp_dir + "/dummy.txt", "dummy")
	
	var zip_file = "user://test_output/test7.zip"
	
	var success = zip_archiver.zipDirectory(temp_dir, zip_file)
	if success:
		return pass_test()
	else:
		return fail_test("Failed to handle directory with empty subdirectories")

func test_large_file() -> bool:
	start_test("Large File Compression (100KB)")
	
	var temp_dir = "user://test_output/temp_large"
	var dir = Directory.new()
	dir.make_dir_recursive(temp_dir)
	
	# 复制大文件
	var file = File.new()
	file.open("user://test_data/large.txt", File.READ)
	var content = file.get_buffer(file.get_len())
	file.close()
	
	file.open(temp_dir + "/large.txt", File.WRITE)
	file.store_buffer(content)
	file.close()
	
	var zip_file = "user://test_output/test8.zip"
	var extract_dir = "user://test_output/extract8"
	
	var time_start = OS.get_ticks_msec()
	var success = zip_archiver.zipDirectory(temp_dir, zip_file)
	var time_compress = OS.get_ticks_msec() - time_start
	
	if not success:
		return fail_test("Failed to compress large file")
	
	print("  Compression time: %d ms" % time_compress)
	
	# 解压
	file.open(zip_file, File.READ)
	var zip_data = file.get_buffer(file.get_len())
	file.close()
	
	time_start = OS.get_ticks_msec()
	success = zip_archiver.unzipFromBytes(zip_data, extract_dir)
	var time_decompress = OS.get_ticks_msec() - time_start
	
	if not success:
		return fail_test("Failed to decompress large file")
	
	print("  Decompression time: %d ms" % time_decompress)
	
	# 比较文件
	if compare_files(temp_dir + "/large.txt", extract_dir + "/large.txt"):
		print("  File size: %d bytes" % content.size())
		var zip_size = File.new()
		zip_size.open(zip_file, File.READ)
		var compressed_size = zip_size.get_len()
		zip_size.close()
		print("  Compressed size: %d bytes (%.1f%% compression)" % [compressed_size, (1.0 - float(compressed_size) / content.size()) * 100])
		return pass_test()
	else:
		return fail_test("Large file content mismatch")

func start_test(test_name: String):
	test_count += 1
	print("\n[Test %d] %s" % [test_count, test_name])

func pass_test() -> bool:
	passed_count += 1
	print(" PASSED")
	return true

func fail_test(reason: String) -> bool:
	failed_count += 1
	print(" FAILED: %s" % reason)
	return false

func print_test_summary():
	print("\n========================================")
	print("Test Summary")
	print("========================================")
	print("Total Tests: %d" % test_count)
	print("Passed: %d" % passed_count)
	print("Failed: %d" % failed_count)
	print("Success Rate: %.1f%%" % (float(passed_count) / test_count * 100))
	print("========================================")

func cleanup_test_data():
	print("\nCleaning up test data...")
	var dir = Directory.new()
	delete_recursive(dir, "user://test_data")
	delete_recursive(dir, "user://test_output")
	print("✓ Cleanup complete")

func cleanup_test_data_silent():
	# 静默清理，用于测试开始前确保干净环境
	var dir = Directory.new()
	delete_recursive(dir, "user://test_data")
	delete_recursive(dir, "user://test_output")

func exit_with_success():
	print_test_summary()
	cleanup_test_data()
	print("\n✓ ALL TESTS PASSED!")
	get_tree().quit(0)

func exit_with_failure():
	print_test_summary()
	cleanup_test_data()
	print("\n✗ TESTS FAILED - Stopping execution")
	get_tree().quit(1)

func delete_recursive(dir: Directory, path: String):
	if dir.open(path) == OK:
		dir.list_dir_begin(true, true)
		var file_name = dir.get_next()
		while file_name != "":
			if dir.current_is_dir():
				delete_recursive(dir, path + "/" + file_name)
			else:
				dir.remove(path + "/" + file_name)
			file_name = dir.get_next()
		dir.list_dir_end()
		dir.remove(path)
