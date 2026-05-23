#include "lab5/resource/document.hpp"
#include "lab5/resource/document_builder.hpp"
#include "lab5/resource/inverted_index.hpp"
#include "lab5/resource/index_store.hpp"
#include "lab5/resource/update_transaction.hpp"
#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace lab5::resource;

TEST_CASE("Document creation and getters", "[document]")
{
    Document doc(100, "test_document.txt", "This is a test document content");

    SECTION("Document ID getter")
    {
        REQUIRE(doc.GetId() == 100);
    }

    SECTION("Document name getter")
    {
        REQUIRE(std::string(doc.GetName()) == "test_document.txt");
    }

    SECTION("Document text getter")
    {
        REQUIRE(std::string(doc.GetText()) == "This is a test document content");
    }
}

TEST_CASE("Document with empty text", "[document]")
{
    Document doc(200, "empty.txt", "");

    REQUIRE(doc.GetId() == 200);
    REQUIRE(doc.GetName() == "empty.txt");
    REQUIRE(doc.GetText().empty());
}

TEST_CASE("Document with long content", "[document]")
{
    std::string longText(1000, 'A'); // 1000 символов 'A'
    Document doc(300, "long.txt", longText);

    REQUIRE(doc.GetText().length() == 1000);
    REQUIRE(doc.GetText()[0] == 'A');
}

TEST_CASE("Add single document and search", "[inverted_index]")
{
    InvertedIndex index;

    Document doc =
        DocumentBuilder().SetId(42).SetName("sample.txt").SetText("quick brown fox jumps over lazy dog").Build();

    index.AddDocument(std::move(doc));

    SECTION("Search for existing word")
    {
        std::vector<int> results = index.SearchWord("fox");
        REQUIRE(results.size() == 1);
        REQUIRE(results[0] == 42);
    }

    SECTION("Search for word that appears once")
    {
        std::vector<int> results = index.SearchWord("quick");
        REQUIRE(results.size() == 1);
        REQUIRE(results[0] == 42);
    }

    SECTION("Search for non-existent word")
    {
        std::vector<int> results = index.SearchWord("elephant");
        REQUIRE(results.empty());
    }
}

TEST_CASE("Word frequency counting", "[inverted_index]")
{
    InvertedIndex index;

    Document doc =
        DocumentBuilder().SetId(10).SetName("repeat.txt").SetText("apple banana apple cherry apple banana").Build();

    index.AddDocument(std::move(doc));

    SECTION("Count of 'apple' (appears 3 times)")
    {
        int count = index.GetWordCountInDocument("apple", 10);
        REQUIRE(count == 3);
    }

    SECTION("Count of 'banana' (appears 2 times)")
    {
        int count = index.GetWordCountInDocument("banana", 10);
        REQUIRE(count == 2);
    }

    SECTION("Count of 'cherry' (appears 1 time)")
    {
        int count = index.GetWordCountInDocument("cherry", 10);
        REQUIRE(count == 1);
    }

    SECTION("Count of non-existent word")
    {
        int count = index.GetWordCountInDocument("grape", 10);
        REQUIRE(count == 0);
    }
}

TEST_CASE("Case insensitive search", "[inverted_index]")
{
    InvertedIndex index;

    Document doc = DocumentBuilder().SetId(5).SetName("mixed_case.txt").SetText("Hello HELLO hello HeLlO").Build();

    index.AddDocument(std::move(doc));

    SECTION("Search with lowercase")
    {
        int count = index.GetWordCountInDocument("hello", 5);
        REQUIRE(count == 4);
    }

    SECTION("Search with UPPERCASE")
    {
        int count = index.GetWordCountInDocument("HELLO", 5);
        REQUIRE(count == 4);
    }

    SECTION("Search with MixedCase")
    {
        int count = index.GetWordCountInDocument("HeLlO", 5);
        REQUIRE(count == 4);
    }

    SECTION("Search results for different casings")
    {
        std::vector<int> resultsLower = index.SearchWord("hello");
        std::vector<int> resultsUpper = index.SearchWord("HELLO");

        REQUIRE(resultsLower == resultsUpper);
    }
}

TEST_CASE("Multiple documents in index", "[inverted_index]")
{
    InvertedIndex index;

    Document doc1 = DocumentBuilder().SetId(1).SetName("doc1.txt").SetText("python java cpp").Build();

    Document doc2 = DocumentBuilder().SetId(2).SetName("doc2.txt").SetText("python python ruby").Build();

    Document doc3 = DocumentBuilder().SetId(3).SetName("doc3.txt").SetText("cpp cpp cpp java").Build();

    index.AddDocument(std::move(doc1));
    index.AddDocument(std::move(doc2));
    index.AddDocument(std::move(doc3));

    SECTION("Search 'python' - appears in docs 1 and 2")
    {
        std::vector<int> results = index.SearchWord("python");
        REQUIRE(results.size() == 2);
        REQUIRE(std::find(results.begin(), results.end(), 1) != results.end());
        REQUIRE(std::find(results.begin(), results.end(), 2) != results.end());
    }

    SECTION("Search 'cpp' - appears in docs 1 and 3")
    {
        std::vector<int> results = index.SearchWord("cpp");
        REQUIRE(results.size() == 2);
        REQUIRE(std::find(results.begin(), results.end(), 1) != results.end());
        REQUIRE(std::find(results.begin(), results.end(), 3) != results.end());
    }

    SECTION("Search 'ruby' - appears only in doc 2")
    {
        std::vector<int> results = index.SearchWord("ruby");
        REQUIRE(results.size() == 1);
        REQUIRE(results[0] == 2);
    }

    SECTION("Search 'java' - appears in docs 1 and 3, different frequencies")
    {
        REQUIRE(index.GetWordCountInDocument("java", 1) == 1);
        REQUIRE(index.GetWordCountInDocument("java", 3) == 1);
        REQUIRE(index.GetWordCountInDocument("java", 2) == 0);
    }
}

TEST_CASE("Remove document from index", "[inverted_index]")
{
    InvertedIndex index;

    Document doc1 = DocumentBuilder().SetId(7).SetName("first.txt").SetText("unique_special_word content").Build();

    Document doc2 =
        DocumentBuilder().SetId(8).SetName("second.txt").SetText("another unique_special_word here").Build();

    index.AddDocument(std::move(doc1));
    index.AddDocument(std::move(doc2));

    SECTION("Before removal - both documents contain 'unique_special_word'")
    {
        std::vector<int> results = index.SearchWord("unique_special_word");
        REQUIRE(results.size() == 2);
    }

    SECTION("After removing first document")
    {
        index.RemoveDocument(7);

        std::vector<int> results = index.SearchWord("unique_special_word");
        REQUIRE(results.size() == 1);
        REQUIRE(results[0] == 8);

        REQUIRE(index.GetWordCountInDocument("unique_special_word", 7) == 0);
    }
}

TEST_CASE("Remove non-existent document", "[inverted_index]")
{
    InvertedIndex index;

    Document doc = DocumentBuilder().SetId(15).SetText("some text").Build();

    index.AddDocument(std::move(doc));

    SECTION("Removing non-existent ID should not affect index")
    {
        index.RemoveDocument(999);

        REQUIRE(index.SearchWord("some").size() == 1);
        REQUIRE(index.GetWordCountInDocument("text", 15) == 1);
    }
}

TEST_CASE("Empty document handling", "[inverted_index]")
{
    InvertedIndex index;

    Document emptyDoc = DocumentBuilder().SetId(99).SetName("empty.txt").SetText("").Build();

    index.AddDocument(std::move(emptyDoc));

    SECTION("Search should return no results")
    {
        std::vector<int> results = index.SearchWord("anything");
        REQUIRE(results.empty());
    }

    SECTION("Word count should be zero")
    {
        int count = index.GetWordCountInDocument("anything", 99);
        REQUIRE(count == 0);
    }
}

TEST_CASE("Document with special characters and numbers", "[inverted_index]")
{
    InvertedIndex index;

    Document doc = DocumentBuilder().SetId(50).SetName("special.txt").SetText("c++ python3 c# java_8 test123").Build();

    index.AddDocument(std::move(doc));

    SECTION("Search with special characters")
    {
        std::vector<int> results = index.SearchWord("c");
        REQUIRE(results.size() == 1);
        REQUIRE(results[0] == 50);
    }

    SECTION("Search with numbers in word")
    {
        std::vector<int> results = index.SearchWord("python3");
        REQUIRE(results.size() == 1);
    }

    SECTION("Search with underscore")
    {
        std::vector<int> results = index.SearchWord("java_8");
        REQUIRE(results.size() == 1);
    }

    SECTION("Mixed alphanumeric")
    {
        std::vector<int> results = index.SearchWord("test123");
        REQUIRE(results.size() == 1);
    }
}

TEST_CASE("Large document performance", "[inverted_index]")
{
    InvertedIndex index;

    std::string largeText;
    for (int i = 0; i < 1000; ++i)
    {
        largeText += "performance test benchmark ";
    }

    Document largeDoc = DocumentBuilder().SetId(1000).SetName("large.txt").SetText(largeText).Build();

    index.AddDocument(std::move(largeDoc));

    SECTION("Word frequency should be correct for repeated words")
    {
        int count = index.GetWordCountInDocument("performance", 1000);
        REQUIRE(count == 1000);
    }

    SECTION("Multiple words frequency")
    {
        REQUIRE(index.GetWordCountInDocument("test", 1000) == 1000);
        REQUIRE(index.GetWordCountInDocument("benchmark", 1000) == 1000);
    }
}

TEST_CASE("DocumentBuilder chain operations", "[document_builder]")
{
    SECTION("Build document with all fields")
    {
        Document doc =
            DocumentBuilder().SetId(777).SetName("chain_test.txt").SetText("built by document builder").Build();

        REQUIRE(doc.GetId() == 777);
        REQUIRE(std::string(doc.GetName()) == "chain_test.txt");
        REQUIRE(std::string(doc.GetText()) == "built by document builder");
    }

    SECTION("Build document with only ID and text")
    {
        Document doc = DocumentBuilder().SetId(888).SetText("only id and text").Build();

        REQUIRE(doc.GetId() == 888);
        REQUIRE(std::string(doc.GetName()).empty());
        REQUIRE(std::string(doc.GetText()) == "only id and text");
    }

    SECTION("Build document with only text")
    {
        Document doc = DocumentBuilder().SetText("just text").Build();

        REQUIRE(doc.GetId() == 0);
        REQUIRE(std::string(doc.GetText()) == "just text");
    }
}

TEST_CASE("Overwrite existing document", "[inverted_index]")
{
    InvertedIndex index;

    Document firstVersion = DocumentBuilder().SetId(555).SetText("first version content").Build();

    Document secondVersion = DocumentBuilder().SetId(555).SetText("second version updated content").Build();

    index.AddDocument(std::move(firstVersion));

    SECTION("Before overwrite")
    {
        REQUIRE(index.GetWordCountInDocument("first", 555) == 1);
        REQUIRE(index.GetWordCountInDocument("version", 555) == 1);
    }
}
TEST_CASE("Text splitting by punctuation", "[index]")
{
    InvertedIndex index;

    SECTION("Sentence with punctuation")
    {
        Document doc = DocumentBuilder().SetId(1).SetText("Hello, world! How are you?").Build();

        index.AddDocument(std::move(doc));

        REQUIRE(index.SearchWord("hello").size() == 1);
        REQUIRE(index.SearchWord("world").size() == 1);
        REQUIRE(index.SearchWord("how").size() == 1);
        REQUIRE(index.SearchWord("are").size() == 1);
        REQUIRE(index.SearchWord("you").size() == 1);

        REQUIRE(index.GetWordCountInDocument("hello", 1) == 1);
    }

    SECTION("Complex punctuation")
    {
        Document doc =
            DocumentBuilder().SetId(2).SetText("C++ is great; Python too! (Really?) [Yes] {No} <Maybe>").Build();

        index.AddDocument(std::move(doc));

        REQUIRE(index.SearchWord("c").size() == 1);
        REQUIRE(index.SearchWord("is").size() == 1);
        REQUIRE(index.SearchWord("great").size() == 1);
        REQUIRE(index.SearchWord("python").size() == 1);
        REQUIRE(index.SearchWord("too").size() == 1);
        REQUIRE(index.SearchWord("really").size() == 1);
        REQUIRE(index.SearchWord("yes").size() == 1);
        REQUIRE(index.SearchWord("no").size() == 1);
        REQUIRE(index.SearchWord("maybe").size() == 1);
    }

    SECTION("Multiple punctuation in a row")
    {
        Document doc = DocumentBuilder().SetId(3).SetText("Wow!!! What?? ... Hello...").Build();

        index.AddDocument(std::move(doc));

        REQUIRE(index.SearchWord("wow").size() == 1);
        REQUIRE(index.SearchWord("what").size() == 1);
        REQUIRE(index.SearchWord("hello").size() == 1);

        REQUIRE(index.GetWordCountInDocument("wow", 3) == 1);
    }

    SECTION("Apostrophes and hyphens")
    {
        Document doc = DocumentBuilder().SetId(4).SetText("don't you know? It's a well-known fact").Build();

        index.AddDocument(std::move(doc));

        REQUIRE(index.SearchWord("don't").size() == 1);
        REQUIRE(index.SearchWord("it's").size() == 1);
        REQUIRE(index.SearchWord("well-known").size() == 1);
    }

    SECTION("Numbers and special characters")
    {
        Document doc = DocumentBuilder().SetId(5).SetText("Version 1.2.3, price $100, emailexample.com").Build();

        index.AddDocument(std::move(doc));

        REQUIRE(index.SearchWord("version").size() == 1);
        REQUIRE(index.SearchWord("1").size() == 1);
        REQUIRE(index.SearchWord("2").size() == 1);
        REQUIRE(index.SearchWord("3").size() == 1);
        REQUIRE(index.SearchWord("price").size() == 1);
        REQUIRE(index.SearchWord("100").size() == 1);
        REQUIRE(index.SearchWord("emailexample").size() == 1);
    }

    SECTION("Empty document")
    {
        InvertedIndex i;

        Document doc = DocumentBuilder().SetId(6).SetText("").Build();

        i.AddDocument(std::move(doc));

        REQUIRE(index.SearchWord("anything").empty());
    }

    SECTION("Document with only punctuation")
    {
        InvertedIndex i;

        Document doc = DocumentBuilder().SetId(7).SetText("...,!?;: -").Build();

        i.AddDocument(std::move(doc));

        REQUIRE(index.SearchWord("anything").empty());
    }
}
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_vector.hpp>

using namespace lab5::resource;

// Тесты для DocumentBuilder (расширение существующих тестов документа)
TEST_CASE("DocumentBuilder creation and chaining", "[document_builder]")
{
    DocumentBuilder builder;
    Document doc = builder.SetId(101).SetName("builder_test.txt").SetText("Built document content").Build();

    SECTION("Builder sets correct ID")
    {
        REQUIRE(doc.GetId() == 101);
    }

    SECTION("Builder sets correct name")
    {
        REQUIRE(doc.GetName() == "builder_test.txt");
    }

    SECTION("Builder sets correct text")
    {
        REQUIRE(doc.GetText() == "Built document content");
    }
}

TEST_CASE("Document with different data types", "[document]")
{
    Document doc1(1, "doc1.txt", "Content 1");
    Document doc2(2, "doc2.txt", "Content 2");

    SECTION("Documents have unique IDs")
    {
        REQUIRE(doc1.GetId() != doc2.GetId());
    }

    SECTION("Documents have different names")
    {
        REQUIRE(doc1.GetName() != doc2.GetName());
    }
}

// Тесты для IndexStore
TEST_CASE("IndexStore basic operations", "[index_store]")
{
    IndexStore store;

    SECTION("Add document successfully")
    {
        Document doc(1, "test.txt", "hello world example");
        auto result = store.AddDocument(doc);
        REQUIRE(result.has_value());
    }

    SECTION("Add document with invalid ID")
    {
        Document doc(0, "invalid.txt", "content");
        auto result = store.AddDocument(doc);
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result.error() == ErrorCode::InvalidDocumentId);
    }

    SECTION("Add document with empty text")
    {
        Document doc(3, "empty.txt", "");
        auto result = store.AddDocument(doc);
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result.error() == ErrorCode::EmptyDocumentText);
    }
}

TEST_CASE("Search operations in IndexStore", "[index_store][search]")
{
    IndexStore store;

    Document doc1(1, "doc1.txt", "The quick brown fox jumps over the lazy dog");
    Document doc2(2, "doc2.txt", "The lazy dog sleeps all day");
    Document doc3(3, "doc3.txt", "Quick brown rabbit runs fast");

    store.AddDocument(doc1);
    store.AddDocument(doc2);
    store.AddDocument(doc3);

    SECTION("Search for existing word")
    {
        auto result = store.SearchWord("the");
        REQUIRE(result.has_value());
        REQUIRE(result.value().size() == 2); // doc1 и doc2 содержат "the"
    }

    SECTION("Search for word with different case")
    {
        auto result = store.SearchWord("QUICK");
        REQUIRE(result.has_value());
        REQUIRE(result.value().size() == 2); // doc1 и doc3 содержат "quick"
    }

    SECTION("Search for non-existing word")
    {
        auto result = store.SearchWord("nonexistent");
        REQUIRE(result.has_value());
        REQUIRE(result.value().empty());
    }

    SECTION("Search with empty word")
    {
        auto result = store.SearchWord("");
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result.error() == ErrorCode::InvalidWord);
    }
}

TEST_CASE("Get word count operations", "[index_store][word_count]")
{
    IndexStore store;

    Document doc(1, "test.txt", "hello hello hello world world");
    store.AddDocument(doc);

    SECTION("Get count of repeated word")
    {
        auto result = store.GetWordCount("hello", 1);
        REQUIRE(result.has_value());
        REQUIRE(result.value() == 3);
    }

    SECTION("Get count of word appearing once")
    {
        auto result = store.GetWordCount("world", 1);
        REQUIRE(result.has_value());
        REQUIRE(result.value() == 2);
    }

    SECTION("Get count of non-existing word")
    {
        auto result = store.GetWordCount("goodbye", 1);
        REQUIRE(result.has_value());
        REQUIRE(result.value() == 0);
    }

    SECTION("Get count for non-existing document")
    {
        auto result = store.GetWordCount("hello", 999);
        REQUIRE(result.has_value());
        REQUIRE(result.value() == 0);
    }
}

TEST_CASE("Remove document operations", "[index_store][remove]")
{
    IndexStore store;

    Document doc1(1, "doc1.txt", "first document content");
    Document doc2(2, "doc2.txt", "second document content");

    store.AddDocument(doc1);
    store.AddDocument(doc2);

    SECTION("Remove existing document")
    {
        auto result = store.RemoveDocument(1);
        REQUIRE(result.has_value());

        auto search_result = store.SearchWord("first");
        REQUIRE(search_result.has_value());
        REQUIRE(search_result.value().empty());
    }

    SECTION("Remove document with invalid ID")
    {
        auto result = store.RemoveDocument(0);
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result.error() == ErrorCode::InvalidDocumentId);
    }

    SECTION("Remove non-existing document")
    {
        auto result = store.RemoveDocument(999);
        REQUIRE(result.has_value());
    }
}

// Тесты для транзакций
TEST_CASE("Transaction basic operations", "[transaction]")
{
    IndexStore store;

    SECTION("Begin transaction successfully")
    {
        auto transaction = store.BeginTransaction();
        REQUIRE(transaction.has_value());
        REQUIRE(transaction.value() != nullptr);
    }

    SECTION("Cannot begin transaction when already active")
    {
        auto transaction1 = store.BeginTransaction();
        REQUIRE(transaction1.has_value());

        auto transaction2 = store.BeginTransaction();
        REQUIRE_FALSE(transaction2.has_value());
        REQUIRE(transaction2.error() == ErrorCode::TransactionNotActive);
    }
}

TEST_CASE("Transaction add operations", "[transaction][add]")
{
    IndexStore store;

    SECTION("Add document in transaction and commit")
    {
        auto transaction_result = store.BeginTransaction();
        REQUIRE(transaction_result.has_value());

        auto transaction = std::move(transaction_result.value());
        Document doc(10, "transaction.txt", "transaction document content");

        auto add_result = transaction->AddDocument(doc);
        REQUIRE(add_result.has_value());

        auto commit_result = transaction->Commit();
        REQUIRE(commit_result.has_value());

        // Проверяем, что документ добавлен
        auto search_result = store.SearchWord("transaction");
        REQUIRE(search_result.has_value());
        REQUIRE(search_result.value().size() == 1);
        REQUIRE(search_result.value()[0] == 10);
    }

    SECTION("Add document with duplicate ID in transaction")
    {
        Document existing_doc(20, "existing.txt", "existing content");
        store.AddDocument(existing_doc);

        auto transaction_result = store.BeginTransaction();
        REQUIRE(transaction_result.has_value());

        auto transaction = std::move(transaction_result.value());
        Document duplicate_doc(20, "duplicate.txt", "duplicate content");

        auto add_result = transaction->AddDocument(duplicate_doc);
        REQUIRE_FALSE(add_result.has_value());
        REQUIRE(add_result.error() == ErrorCode::DuplicateDocumentId);
    }

    SECTION("Add multiple documents in one transaction")
    {
        auto transaction_result = store.BeginTransaction();
        REQUIRE(transaction_result.has_value());

        auto transaction = std::move(transaction_result.value());

        Document doc1(30, "doc1.txt", "first document");
        Document doc2(31, "doc2.txt", "second document");
        Document doc3(32, "doc3.txt", "third document");

        REQUIRE(transaction->AddDocument(doc1).has_value());
        REQUIRE(transaction->AddDocument(doc2).has_value());
        REQUIRE(transaction->AddDocument(doc3).has_value());

        REQUIRE(transaction->Commit().has_value());

        // Проверяем, что все документы добавлены
        auto search_result = store.SearchWord("document");
        REQUIRE(search_result.has_value());
        REQUIRE(search_result.value().size() == 3);
    }
}

TEST_CASE("Transaction auto rollback", "[transaction][rollback]")
{
    IndexStore store;

    SECTION("Transaction rolls back when destroyed without commit")
    {
        {
            auto transaction_result = store.BeginTransaction();
            REQUIRE(transaction_result.has_value());

            auto transaction = std::move(transaction_result.value());
            Document doc(40, "rollback.txt", "this document should be rolled back");

            REQUIRE(transaction->AddDocument(doc).has_value());

        }

        // Проверяем, что документ не был добавлен
        auto search_result = store.SearchWord("rollback");
        REQUIRE(search_result.has_value());
        REQUIRE(search_result.value().empty());
    }

    SECTION("Transaction can be explicitly rolled back by reset")
    {
        auto transaction_result = store.BeginTransaction();
        REQUIRE(transaction_result.has_value());

        auto transaction = std::move(transaction_result.value());
        Document doc(41, "explicit.txt", "explicit rollback document");

        REQUIRE(transaction->AddDocument(doc).has_value());
        transaction.reset();

        auto search_result = store.SearchWord("explicit");
        REQUIRE(search_result.has_value());
        REQUIRE(search_result.value().empty());
    }
}

TEST_CASE("Transaction remove operations", "[transaction][remove]")
{
    IndexStore store;

    Document doc(50, "toremove.txt", "document to be removed");
    store.AddDocument(doc);

    SECTION("Remove document in transaction and commit")
    {
        auto transaction_result = store.BeginTransaction();
        REQUIRE(transaction_result.has_value());

        auto transaction = std::move(transaction_result.value());

        auto remove_result = transaction->RemoveDocument(50);
        REQUIRE(remove_result.has_value());

        REQUIRE(transaction->Commit().has_value());

        auto search_result = store.SearchWord("toremove");
        REQUIRE(search_result.has_value());
        REQUIRE(search_result.value().empty());
    }
}

TEST_CASE("Transaction mixed operations", "[transaction][mixed]")
{
    IndexStore store;

    Document doc1(60, "keep.txt", "this document stays");
    store.AddDocument(doc1);

    SECTION("Add and remove in same transaction")
    {
        auto transaction_result = store.BeginTransaction();
        REQUIRE(transaction_result.has_value());

        auto transaction = std::move(transaction_result.value());

        Document doc2(61, "new.txt", "new document");
        REQUIRE(transaction->AddDocument(doc2).has_value());
        REQUIRE(transaction->RemoveDocument(60).has_value());

        REQUIRE(transaction->Commit().has_value());

        auto search_keep = store.SearchWord("stays");
        REQUIRE(search_keep.has_value());
        REQUIRE(search_keep.value().empty());

        auto search_new = store.SearchWord("new");
        REQUIRE(search_new.has_value());
        REQUIRE(search_new.value().size() == 1);
        REQUIRE(search_new.value()[0] == 61);
    }
}

TEST_CASE("Transaction error handling", "[transaction][errors]")
{
    IndexStore store;

    SECTION("Cannot use transaction after commit")
    {
        auto transaction_result = store.BeginTransaction();
        REQUIRE(transaction_result.has_value());

        auto transaction = std::move(transaction_result.value());

        Document doc(70, "aftercommit.txt", "should fail");
        REQUIRE(transaction->AddDocument(doc).has_value());
        REQUIRE(transaction->Commit().has_value());

        // Попытка использовать после коммита
        auto add_result = transaction->AddDocument(doc);
        REQUIRE_FALSE(add_result.has_value());
    }

    SECTION("Add invalid document in transaction")
    {
        auto transaction_result = store.BeginTransaction();
        REQUIRE(transaction_result.has_value());

        auto transaction = std::move(transaction_result.value());

        Document invalid_doc(0, "invalid.txt", "content");
        auto add_result = transaction->AddDocument(invalid_doc);
        REQUIRE_FALSE(add_result.has_value());
        REQUIRE(add_result.error() == ErrorCode::InvalidDocumentId);
    }
}

TEST_CASE("Complex search scenarios", "[index_store][complex]")
{
    IndexStore store;

    Document doc1(80, "programming.txt", "C is a powerful programming language");
    Document doc2(81, "python.txt", "Python is great for data science");
    Document doc3(82, "both.txt", "Learning both C++ and Python is beneficial");

    store.AddDocument(doc1);
    store.AddDocument(doc2);
    store.AddDocument(doc3);

    SECTION("Search for word appearing in multiple documents")
    {
        auto result = store.SearchWord("is");
        REQUIRE(result.has_value());
        REQUIRE(result.value().size() == 3);
    }
}
