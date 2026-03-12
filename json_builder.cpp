#include "json_builder.h"

namespace json {
	Builder::StateAfterKey Builder::Key(std::string key) {
		if (NeedAKey()) {
			key_ = std::move(key);
			return StateAfterKey(*this);
		}
		throw std::logic_error("A key doesn't need here");
	}

	Builder& Builder::Value(Node value) {
		CheckKeyError();
		if (nodes_stack_.empty()) {
			if (root_.IsNull()) {
				root_ = std::move(value);
			}
			else {
				throw std::logic_error("Builder already done");
			}
		}
		else if (nodes_stack_.back()->IsArray()) {
			nodes_stack_.back()->AsArray().push_back(std::move(value));
		}
		else if (nodes_stack_.back()->IsMap()) {
			nodes_stack_.back()->AsMap()[std::move(*key_)] = std::move(value);
			key_ = std::nullopt;
		}
		else {
			throw std::logic_error("Doesn't expected value command");
		}
		return *this;
	}

	Builder::StateInMap Builder::StartDict() {
		CheckRootHasValue();
		CheckKeyError();
		if (nodes_stack_.empty()) {
			nodes_stack_.push_back(new Node{ Dict{} });
		}
		else if (nodes_stack_.back()->IsArray()) {
			auto& arr = nodes_stack_.back()->AsArray();
			arr.push_back(Node{ Dict{} });
			nodes_stack_.push_back(&arr.back());
		}
		else if (nodes_stack_.back()->IsMap()) {
			auto& map = nodes_stack_.back()->AsMap();
			map[*key_] = Node{ Dict{} };
			nodes_stack_.push_back(&map[*key_]);
			key_ = std::nullopt;
		}
		else {
			throw std::logic_error("Unexpected value of nodes stack");
		}

		return StateInMap(*this);
	}

	Builder& Builder::EndDict() {
		CheckRootHasValue();
		if (!NeedAKey()) {
			throw std::logic_error("Must be needed key statement");
		}
		if (key_.has_value()) {
			throw std::logic_error("Expected Dict value");
		}
		if (nodes_stack_.size() == 0) {
			throw std::logic_error("Uncorrect using EndDict");
		}
		if (!nodes_stack_.back()->IsMap()) {
			throw std::logic_error("Last openned container is not a Dict");
		}
		if (nodes_stack_.size() == 1) {
			root_ = std::move(*nodes_stack_.back());
			delete nodes_stack_.back();
		}
		nodes_stack_.pop_back();
		return *this;
	}

	Builder::StateInArray Builder::StartArray() {
		CheckRootHasValue();
		CheckKeyError();
		if (nodes_stack_.empty()) {
			nodes_stack_.push_back(new Node{ Array{} });
		}
		else if (nodes_stack_.back()->IsArray()) {
			auto& arr = nodes_stack_.back()->AsArray();
			arr.push_back(Node{ Array{} });
			nodes_stack_.push_back(&arr.back());
		}
		else if (nodes_stack_.back()->IsMap()) {
			auto& map = nodes_stack_.back()->AsMap();
			map[*key_] = Node{ Array{} };
			nodes_stack_.push_back(&map[*key_]);
			key_ = std::nullopt;
		}
		else {
			throw std::logic_error("Unexpected value of nodes stack");
		}

		return StateInArray(*this);
	}

	Builder& Builder::EndArray() {
		CheckRootHasValue();
		CheckKeyError();
		if (key_.has_value()) {
			throw std::logic_error("Expected Dict value");
		}
		if (nodes_stack_.size() == 0) {
			throw std::logic_error("Uncorrect using EndArray");
		}
		if (!nodes_stack_.back()->IsArray()) {
			throw std::logic_error("Last openned container is not an Array");
		}
		if (nodes_stack_.size() == 1) {
			root_ = std::move(*nodes_stack_.back());
			delete nodes_stack_.back();
		}
		nodes_stack_.pop_back();
		return *this;
	}

	Node& Builder::Build() {
		if (root_.IsNull()) {
			throw std::logic_error("Result is not ready to build");
		}
		return root_;
	}

	bool Builder::NeedAKey() {
		if (!nodes_stack_.empty() && nodes_stack_.back()->IsMap()
			&& !key_.has_value())
		{
			return true;
		}
		return false;
	}
	void Builder::CheckKeyError() {
		if (NeedAKey()) {
			throw std::logic_error("Expected key command");
		}
	}
	void Builder::CheckRootHasValue() {
		if (!root_.IsNull()) {
			throw std::logic_error("Expected build");
		}
	}
}//namespace json


