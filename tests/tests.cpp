#include "../src/resource_core/include/document_builder.hpp"
#include "../src/resource_core/include/index_store.hpp"
#include "../src/resource_core/include/update_transaction.hpp"
#include <catch2/catch_all.hpp>

TEST_CASE("Document: Basic document properties", "[document]")
{
    Document doc(1, "test.txt", "Hello world");

    REQUIRE(doc.id() == 1);
    REQUIRE(doc.name() == "test.txt");
    REQUIRE(doc.content() == "Hello world");
}

TEST_CASE("Document: Comparison by ID only", "[document]")
{
    Document doc1(1, "file1.txt", "Content 1");
    Document doc2(1, "file2.txt", "Content 2");
    Document doc3(2, "file3.txt", "Content 3");

    REQUIRE(doc1 == doc2);
    REQUIRE(!(doc1 != doc2));

    REQUIRE(doc1 != doc3);
    REQUIRE(!(doc1 == doc3));
}

TEST_CASE("Document: Empty document creation", "[document]")
{
    Document doc(5, "", "");

    REQUIRE(doc.id() == 5);
    REQUIRE(doc.name().empty());
    REQUIRE(doc.content().empty());
}

TEST_CASE("Document: Special characters in document", "[document]")
{
    Document doc(42, "file.txt", "Hello, world! @#$%");

    REQUIRE(doc.id() == 42);
    REQUIRE(doc.name() == "file.txt");
    REQUIRE(doc.content() == "Hello, world! @#$%");
}

TEST_CASE("Document: Large content handling", "[document]")
{
    std::string long_content(10000, 'a');
    Document doc(100, "large.txt", long_content);

    REQUIRE(doc.content().size() == 10000);
}

TEST_CASE("DocumentBuilder: Tokenize text into words", "[document_builder]")
{
    std::string text = "Hello, World! How are you?";
    auto tokens = DocumentBuilder::tokenize(text);

    REQUIRE(tokens.size() == 5);
    REQUIRE(tokens[0] == "hello");
    REQUIRE(tokens[1] == "world");
    REQUIRE(tokens[2] == "how");
    REQUIRE(tokens[3] == "are");
    REQUIRE(tokens[4] == "you");
}

TEST_CASE("DocumentBuilder: Word normalization to lowercase", "[document_builder]")
{
    REQUIRE(DocumentBuilder::normalize_word("HELLO") == "hello");
    REQUIRE(DocumentBuilder::normalize_word("WoRLd") == "world");
    REQUIRE(DocumentBuilder::normalize_word("Test123") == "test123");
    REQUIRE(DocumentBuilder::normalize_word("_underscore_") == "_underscore_");
}

TEST_CASE("DocumentBuilder: Remove punctuation from text", "[document_builder]")
{
    auto tokens = DocumentBuilder::tokenize("Hello... world!!! test.");

    REQUIRE(tokens.size() == 3);
    REQUIRE(tokens[0] == "hello");
    REQUIRE(tokens[1] == "world");
    REQUIRE(tokens[2] == "test");
}

TEST_CASE("DocumentBuilder: Create document from builder", "[document_builder]")
{
    auto doc = DocumentBuilder::create(1, "test.txt", "Hello world");

    REQUIRE(doc.id() == 1);
    REQUIRE(doc.name() == "test.txt");
}

TEST_CASE("DocumentBuilder: Handle empty text input", "[document_builder]")
{
    auto tokens = DocumentBuilder::tokenize("");

    REQUIRE(tokens.empty());
}

TEST_CASE("DocumentBuilder: Handle words with punctuation only", "[document_builder]")
{
    std::string text = "C++, Python, Java!";
    auto tokens = DocumentBuilder::tokenize(text);

    REQUIRE(tokens.size() == 3);
    REQUIRE(tokens[0] == "c");
    REQUIRE(tokens[1] == "python");
    REQUIRE(tokens[2] == "java");
}

TEST_CASE("DocumentBuilder: Handle words with numbers and underscores", "[document_builder]")
{
    std::string text = "test123 456def test_456";
    auto tokens = DocumentBuilder::tokenize(text);

    REQUIRE(tokens.size() == 3);
    REQUIRE(tokens[0] == "test123");
    REQUIRE(tokens[1] == "456def");
    REQUIRE(tokens[2] == "test_456");
}

TEST_CASE("IndexStore: Add document to store", "[index_store]")
{
    IndexStore store;

    Document doc(1, "test.txt", "Hello world");
    auto result = store.add_document(doc);

    REQUIRE(result.has_value());
    REQUIRE(store.document_count() == 1);
}

TEST_CASE("IndexStore: Search for document by word", "[index_store]")
{
    IndexStore store;

    Document doc(1, "test.txt", "Hello world");
    store.add_document(doc);

    auto result = store.search("hello");
    REQUIRE(result.has_value());
    REQUIRE(result.value().size() == 1);
    REQUIRE(result.value()[0]->id() == 1);
}

TEST_CASE("IndexStore: Remove document from store", "[index_store]")
{
    IndexStore store;

    Document doc(1, "test.txt", "Hello world");
    store.add_document(doc);

    auto result = store.remove_document(1);
    REQUIRE(result.has_value());
    REQUIRE(store.document_count() == 0);
}

TEST_CASE("IndexStore: Error when removing non-existent document", "[index_store]")
{
    IndexStore store;

    auto result = store.remove_document(999);
    REQUIRE(!result.has_value());
    REQUIRE(result.error() == ErrorCode::DOCUMENT_NOT_FOUND);
}

TEST_CASE("IndexStore: Reject document with invalid ID (zero)", "[index_store]")
{
    IndexStore store;

    Document bad_id(0, "test.txt", "content");
    auto result = store.add_document(bad_id);

    REQUIRE(!result.has_value());
    REQUIRE(result.error() == ErrorCode::INVALID_DOCUMENT_ID);
}

TEST_CASE("IndexStore: Reject document with empty name", "[index_store]")
{
    IndexStore store;

    Document bad_name(1, "", "content");
    auto result = store.add_document(bad_name);

    REQUIRE(!result.has_value());
    REQUIRE(result.error() == ErrorCode::EMPTY_DOCUMENT_NAME);
}

TEST_CASE("IndexStore: Error when searching with empty word", "[index_store]")
{
    IndexStore store;

    auto result = store.search("");
    REQUIRE(!result.has_value());
    REQUIRE(result.error() == ErrorCode::EMPTY_SEARCH_WORD);
}

TEST_CASE("IndexStore: Get word occurrence count", "[index_store]")
{
    IndexStore store;

    Document doc(1, "test.txt", "hello hello world");
    store.add_document(doc);

    auto result = store.get_occurrences("hello");
    REQUIRE(result.has_value());

    auto& occurrences = result.value();
    REQUIRE(occurrences.at(1) == 2);
}

TEST_CASE("IndexStore: Get document by ID", "[index_store]")
{
    IndexStore store;

    Document doc(42, "test.txt", "content");
    store.add_document(doc);

    auto result = store.get_document(42);
    REQUIRE(result.has_value());
    REQUIRE(result.value()->id() == 42);
}

TEST_CASE("IndexStore: Error when getting non-existent document", "[index_store]")
{
    IndexStore store;

    auto result = store.get_document(999);
    REQUIRE(!result.has_value());
    REQUIRE(result.error() == ErrorCode::DOCUMENT_NOT_FOUND);
}

TEST_CASE("IndexStore: Statistics tracking", "[index_store]")
{
    IndexStore store;

    Document doc1(1, "file1.txt", "hello world test");
    Document doc2(2, "file2.txt", "hello world");

    store.add_document(doc1);
    store.add_document(doc2);

    REQUIRE(store.document_count() == 2);
    REQUIRE(store.word_count() == 3);
}

TEST_CASE("IndexStore: Multiple document addition", "[index_store]")
{
    IndexStore store;

    for (int i = 1; i <= 5; ++i)
    {
        Document doc(static_cast<Document::DocumentId>(i), "file" + std::to_string(i) + ".txt",
                     "content " + std::to_string(i));
        store.add_document(doc);
    }

    REQUIRE(store.document_count() == 5);
}

TEST_CASE("InvertedIndex: Add document to index", "[inverted_index]")
{
    InvertedIndex index;

    Document doc(1, "test.txt", "Hello world");
    auto doc_ptr = std::make_shared<const Document>(doc);

    std::vector<std::string> words = {"hello", "world"};
    index.add_document(words, doc_ptr);

    REQUIRE(index.document_count() == 1);
    REQUIRE(index.word_count() == 2);
}

TEST_CASE("InvertedIndex: Search for words", "[inverted_index]")
{
    InvertedIndex index;

    Document doc(1, "test.txt", "Hello world");
    auto doc_ptr = std::make_shared<const Document>(doc);

    std::vector<std::string> words = {"hello", "world"};
    index.add_document(words, doc_ptr);

    auto results = index.search("hello");
    REQUIRE(results.size() == 1);
    REQUIRE(results[0]->id() == 1);

    auto empty = index.search("notfound");
    REQUIRE(empty.empty());
}

TEST_CASE("InvertedIndex: Track word occurrence frequency", "[inverted_index]")
{
    InvertedIndex index;

    Document doc(1, "test.txt", "hello hello world");
    auto doc_ptr = std::make_shared<const Document>(doc);

    std::vector<std::string> words = {"hello", "hello", "world"};
    index.add_document(words, doc_ptr);

    auto& hello_occ = index.get_occurrences("hello");
    REQUIRE(hello_occ.at(1) == 2);

    auto& world_occ = index.get_occurrences("world");
    REQUIRE(world_occ.at(1) == 1);
}

TEST_CASE("InvertedIndex: Remove document from index", "[inverted_index]")
{
    InvertedIndex index;

    Document doc1(1, "test1.txt", "hello");
    Document doc2(2, "test2.txt", "hello world");

    auto ptr1 = std::make_shared<const Document>(doc1);
    auto ptr2 = std::make_shared<const Document>(doc2);

    index.add_document({"hello"}, ptr1);
    index.add_document({"hello", "world"}, ptr2);

    REQUIRE(index.document_count() == 2);

    index.remove_document(1);
    REQUIRE(index.document_count() == 1);

    auto results = index.search("hello");
    REQUIRE(results.size() == 1);
    REQUIRE(results[0]->id() == 2);

    index.remove_document(2);
    REQUIRE(index.document_count() == 0);
    REQUIRE(index.word_count() == 0);
}

TEST_CASE("InvertedIndex: Same word in multiple documents", "[inverted_index]")
{
    InvertedIndex index;

    Document doc1(1, "file1.txt", "test");
    Document doc2(2, "file2.txt", "test");
    Document doc3(3, "file3.txt", "test");

    auto ptr1 = std::make_shared<const Document>(doc1);
    auto ptr2 = std::make_shared<const Document>(doc2);
    auto ptr3 = std::make_shared<const Document>(doc3);

    index.add_document({"test"}, ptr1);
    index.add_document({"test"}, ptr2);
    index.add_document({"test"}, ptr3);

    auto results = index.search("test");
    REQUIRE(results.size() == 3);
}

TEST_CASE("InvertedIndex: Replace document with same ID", "[inverted_index]")
{
    InvertedIndex index;

    Document doc1(1, "old.txt", "old content");
    auto ptr1 = std::make_shared<const Document>(doc1);
    index.add_document({"old", "content"}, ptr1);

    REQUIRE(index.word_count() == 2);

    Document doc2(1, "new.txt", "new data");
    auto ptr2 = std::make_shared<const Document>(doc2);
    index.add_document({"new", "data"}, ptr2);

    REQUIRE(index.document_count() == 1);

    REQUIRE(index.search("old").empty());
    REQUIRE(index.search("content").empty());

    REQUIRE(index.search("new").size() == 1);
    REQUIRE(index.search("data").size() == 1);
}

TEST_CASE("InvertedIndex: Check if word exists", "[inverted_index]")
{
    InvertedIndex index;

    Document doc(1, "test.txt", "hello");
    auto ptr = std::make_shared<const Document>(doc);
    index.add_document({"hello"}, ptr);

    REQUIRE(index.contains_word("hello") == true);
    REQUIRE(index.contains_word("world") == false);
}

TEST_CASE("InvertedIndex: Get all indexed words", "[inverted_index]")
{
    InvertedIndex index;

    Document doc(1, "test.txt", "hello world test");
    auto ptr = std::make_shared<const Document>(doc);
    index.add_document({"hello", "world", "test"}, ptr);

    auto words = index.get_all_words();
    REQUIRE(words.size() == 3);
    REQUIRE(std::find(words.begin(), words.end(), "hello") != words.end());
    REQUIRE(std::find(words.begin(), words.end(), "world") != words.end());
    REQUIRE(std::find(words.begin(), words.end(), "test") != words.end());
}

TEST_CASE("InvertedIndex: Retrieve document by ID", "[inverted_index]")
{
    InvertedIndex index;

    Document doc(42, "test.txt", "content");
    auto ptr = std::make_shared<const Document>(doc);
    index.add_document({"content"}, ptr);

    auto retrieved = index.get_document(42);
    REQUIRE(retrieved != nullptr);
    REQUIRE(retrieved->id() == 42);
    REQUIRE(retrieved->name() == "test.txt");

    auto null_doc = index.get_document(999);
    REQUIRE(null_doc == nullptr);
}

TEST_CASE("UpdateTransaction: Basic transaction with commit", "[update_transaction]")
{
    IndexStore store;

    {
        auto txn = store.begin_transaction();

        Document doc(1, "test.txt", "Hello world");
        auto result = txn.add_document(doc);
        REQUIRE(result.has_value());

        result = txn.commit();
        REQUIRE(result.has_value());
    }

    REQUIRE(store.document_count() == 1);
}

TEST_CASE("UpdateTransaction: Automatic rollback when transaction goes out of scope", "[update_transaction]")
{
    IndexStore store;

    Document initial(1, "initial.txt", "initial");
    store.add_document(initial);

    {
        auto txn = store.begin_transaction();

        Document doc(2, "test.txt", "Hello world");
        txn.add_document(doc);
    }

    REQUIRE(store.document_count() == 1);
}

TEST_CASE("UpdateTransaction: Search within active transaction", "[update_transaction]")
{
    IndexStore store;

    auto txn = store.begin_transaction();

    Document doc(1, "test.txt", "Hello world");
    txn.add_document(doc);

    auto result = txn.search("hello");
    REQUIRE(result.has_value());
    REQUIRE(result.value().size() == 1);

    txn.commit();
}

TEST_CASE("UpdateTransaction: Remove document in transaction without commit", "[update_transaction]")
{
    IndexStore store;

    Document doc(1, "test.txt", "content");
    store.add_document(doc);

    {
        auto txn = store.begin_transaction();

        auto result = txn.remove_document(1);
        REQUIRE(result.has_value());
    }

    REQUIRE(store.document_count() == 1);
}

TEST_CASE("UpdateTransaction: Error when operating on inactive transaction", "[update_transaction]")
{
    IndexStore store;

    auto txn = store.begin_transaction();

    Document doc(1, "test.txt", "content");
    auto result = txn.add_document(doc);
    REQUIRE(result.has_value());

    result = txn.commit();
    REQUIRE(result.has_value());

    Document doc2(2, "test2.txt", "content2");
    result = txn.add_document(doc2);
    REQUIRE(!result.has_value());
    REQUIRE(result.error() == ErrorCode::TRANSACTION_NOT_ACTIVE);
}

TEST_CASE("UpdateTransaction: Explicit rollback", "[update_transaction]")
{
    IndexStore store;

    Document initial(1, "initial.txt", "initial");
    store.add_document(initial);

    auto txn = store.begin_transaction();

    Document doc(2, "test.txt", "content");
    txn.add_document(doc);

    txn.rollback();

    REQUIRE(store.document_count() == 1);
}

TEST_CASE("UpdateTransaction: Move semantics support", "[update_transaction]")
{
    IndexStore store;

    auto txn1 = store.begin_transaction();

    Document doc(1, "test.txt", "content");
    txn1.add_document(doc);

    auto txn2 = std::move(txn1);

    REQUIRE(txn1.is_active() == false);
    REQUIRE(txn2.is_active() == true);

    txn2.commit();

    REQUIRE(store.document_count() == 1);
}

TEST_CASE("UpdateTransaction: Check transaction active state", "[update_transaction]")
{
    IndexStore store;

    auto txn = store.begin_transaction();
    REQUIRE(txn.is_active() == true);

    txn.commit();
    REQUIRE(txn.is_active() == false);
}

TEST_CASE("UpdateTransaction: Multiple documents in one transaction", "[update_transaction]")
{
    IndexStore store;

    {
        auto txn = store.begin_transaction();

        for (int i = 1; i <= 5; ++i)
        {
            Document doc(static_cast<Document::DocumentId>(i), "file" + std::to_string(i) + ".txt", "content");
            auto result = txn.add_document(doc);
            REQUIRE(result.has_value());
        }

        txn.commit();
    }

    REQUIRE(store.document_count() == 5);
}

TEST_CASE("UpdateTransaction: Rollback on error", "[update_transaction]")
{
    IndexStore store;

    Document initial(1, "initial.txt", "initial");
    store.add_document(initial);

    {
        auto txn = store.begin_transaction();

        Document doc(2, "test.txt", "content");
        txn.add_document(doc);

        Document bad_doc(0, "bad.txt", "bad");
        auto result = txn.add_document(bad_doc);
        REQUIRE(!result.has_value());
    }

    REQUIRE(store.document_count() == 1);
}