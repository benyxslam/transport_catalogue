#pragma once

#include "json.h"
#include <optional>
#include <memory>

namespace json {
	class Builder {
	private:
		class BuilderFSM;
		class StateAfterKey;
		class StateInMap;
		class StateInArray;

	public:
		Builder() = default;

		StateAfterKey Key(std::string key);
		Builder& Value(Node value);
		StateInMap StartDict();
		Builder& EndDict();
		StateInArray StartArray();
		Builder& EndArray();
		Node& Build();

	private: //methods
		bool NeedAKey();
		void CheckKeyError();
		void CheckRootHasValue();

	private: //fields
		Node root_;
		std::vector<Node*> nodes_stack_;
		std::optional<std::string> key_;

	private: //classes
		class BuilderFSM {
		public:
			explicit BuilderFSM(Builder& owner) : owner_(owner) {}

			StateAfterKey Key(const std::string& key) { return owner_.Key(key); }
			Builder& Value(const Node& value) { return owner_.Value(value); }
			StateInMap StartDict() { return owner_.StartDict(); }
			Builder& EndDict() { return owner_.EndDict(); }
			StateInArray StartArray() { return owner_.StartArray(); }
			Builder& EndArray() { return owner_.EndArray(); }
			Node& Build() { return owner_.Build(); }

		protected:
			Builder& owner_;
		};

		class StateAfterKey : public BuilderFSM {
		public:
			explicit StateAfterKey(Builder& owner) : BuilderFSM(owner) {}

			StateInMap Value(const Node& value) { return StateInMap(owner_.Value(value)); }
			StateAfterKey Key(std::string key) = delete;
			Builder& EndDict() = delete;
			Builder& EndArray() = delete;
			Node& Build() = delete;
		};

		class StateInMap : public BuilderFSM {
		public:
			explicit StateInMap(Builder& owner) : BuilderFSM(owner) {}

			Builder& Value(const Node& value) = delete;
			StateInMap StartDict() = delete;
			StateInArray StartArray() = delete;
			Builder& EndArray() = delete;
			Node& Build() = delete;
		};

		class StateInArray : public BuilderFSM {
		public:
			explicit StateInArray(Builder& owner) : BuilderFSM(owner) {}

			StateInArray Value(const Node& value) {	return StateInArray(owner_.Value(value)); }
			StateAfterKey Key(const std::string& key) = delete;
			Builder& EndDict() = delete;
			Node& Build() = delete;
		};
	};

	

} //end nsmespace json