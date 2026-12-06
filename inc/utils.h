
#include <iostream>
#include <unordered_set>
#include <vector>
#include <algorithm>
#include <tuple>
#include <string>
#include <unordered_map>


/*
 * Extracts the first integer from line that is separated from the command by a space or tab
 * @return A tuple Containing the extracted id as int, start index of id in line, end index of id in line
 */
std::tuple<int, std::size_t, std::size_t> get_id_from_line(const std::string &line);



/*
 * Extracts the first string from line that is separated from the command by a space or tab
 * Identifies strings by surrounding quotes, TODO: check if any commands allow using unquoted strings
 */
std::tuple<std::string, std::size_t, std::size_t> get_string_from_line(const std::string &line);



/*
  * Preprocesses line by trimming leading whitespace and removing UTF-8 BOM if present, also removes carriage returns and splits possible commands from comments
  * @return A tuple containing the preprocessed command part and the comment
  */
std::tuple<std::string, std::string> preprocess_line(const std::string &line);

/*
 * Outputs error messages if any id type exceeds the maximum id for that type, takes the current id table as an argument.
 */
void check_max_id_violation(int current_id_table[]);

/*
  * Outputs error messages if any id type overlaps within the target id table
  */
void check_target_id_overlap(std::vector<int> id_found_in_file[], std::vector<int> id_remapped_in_file[]);



/*
 * Put constraint on Items for the DualMap class so we can properly return the querying id and name rather than one of the associated ids
 * without this some Nations get remapped to their EA id from the MA one
*/
template <class Item>
concept IdNameItem = requires(Item item) {
  { std::get<0>(item) } -> std::convertible_to<int>;
  { std::get<1>(item) } -> std::convertible_to<std::string>;
};
/*
 * A helper class to maintain a mapping between names and ids for a certain type, as well as a mapping from id to the actual item for easy retrieval
 */
template <IdNameItem Item>
class DualMap {
private:
  std::unordered_map<std::string, int> name_to_id;
  std::unordered_map<int, std::string> id_to_name; // necessary to retrieve name key
  std::unordered_map<int, Item> id_to_item;
  // Some names in basegame are associated with multiple ids, if they haven't been remapped yet we need to retrieve the querying
  // if another id is still valid it should be returned when querying itself because that one has not been overwritten
  // e.g. T'ien Ch'i has 3 associated ids, if they haven't been remapped yet we definitely need to return the querying one
  // if one has been remapped querying that specific one should work fine but querying by name is undefined and can return either of them
  std::unordered_set<int> valid_id_set;   // keeps track of still valid ids, 
  //TODO: currently stacks modifications to basegame stuff on top of each other, so if e.g. a basegame nation is replaced and another mod adds something to it, that might have unforseen consequences.
  // maybe give warnings in case something like that happens

public:
  // map id to item and name to id
  void insert(int id, std::string name, Item item) {
    // change all strings to lowercase for case insensitive search as some commands like #selectspell are case insensitive
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    id_to_item.insert({id, item});
    id_to_name.insert({id, name});
    name_to_id.insert({name, id});
    valid_id_set.insert(id);
  }

  Item *find_by_id(int id) {
    auto it = id_to_item.find(id);
    if (it == id_to_item.end()) {
      return nullptr;
    }
    auto &item = it->second;
    // if this id is still valid, return it, otherwise return the mapped one
    if (valid_id_set.find(id) != valid_id_set.end()) {
      std::get<0>(item) = id;

      // ensure that retrieved id matches querying id
      auto name_it = id_to_name.find(id);
      if (name_it != id_to_name.end()) {
        std::get<1>(item) = name_it->second;
      }
    }

    return &item;
  }

  //TODO: maybe print a warning if multiple ids are associated with the same name, as it is not really clear which one should be returned
  Item *find_by_name(std::string name) {
    // change all strings to lowercase for case insensitive search as some commands like #selectspell are case insensitive
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    auto it = name_to_id.find(name);
    if (it == name_to_id.end()) {
      return nullptr;
    }
    return find_by_id(it->second);
  }

  int *find_id_by_name(std::string name) {
    // change all strings to lowercase for case insensitive search as some commands like #selectspell are case insensitive
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    auto it = name_to_id.find(name);
    if (it == name_to_id.end()) {
      return nullptr;
    }
    return &it->second;
  }

  std::string *find_name_by_id(int id) {
    auto it = id_to_name.find(id);
    if (it == id_to_name.end()) {
      return nullptr;
    }
    return &it->second;
  }

  // only supports updating the target, not the name and id combination
  void update_item(int id, Item item) {
    // remove old id from valid_id_set
    id_to_item[id] = item;
    // if both the id and new id inside item are already present in the valid_id_set and the name doesn't change we don't change valid_id_set
    if (valid_id_set.find(id) != valid_id_set.end() && valid_id_set.find(std::get<0>(item)) != valid_id_set.end()) {
      return;
    }
    valid_id_set.erase(id);
    // insert new id into valid_id_set so it can be retrieved
    valid_id_set.insert(std::get<0>(item));
  }
};
