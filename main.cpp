#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/io.h>
#include <dirent.h>

using namespace std;

bool is_sym_lnk(const string &path) {
  char buf[1024];
  if(readlink(path.c_str(), buf, sizeof(buf)) < 0)
    return false;
  return true;
}

int str2int(const string &s) {
  stringstream ss(s);
  int x = 0;
  ss >> x;
  return x;
}

string int2str(int x) {
  stringstream ss;
  ss << x;
  return ss.str();
}

string timestamp_now() {
  time_t t = time(NULL);
  struct tm *tmv = localtime(&t);
  if(!tmv) return "";

  int arr[6] = {
    tmv->tm_year + 1900,
    tmv->tm_mon + 1,
    tmv->tm_mday,
    tmv->tm_hour,
    tmv->tm_min,
    tmv->tm_sec
  };

  string s = "";
  for(int i = 0; i < 6; i++) {
    string v = int2str(arr[i]);
    if(v.size() == 1) v = "0" + v;
    if(i == 3) s += "_";
    s += v;
  }
  return s;
}

void replace_all(string &s, const string &from, const string &to) {
  if(from.empty()) return;

  size_t pos = 0;
  while((pos = s.find(from, pos)) != string::npos) {
    s.replace(pos, from.length(), to);
    pos += to.length();
  }
}

void split_words(vector<string> &out, const string &s) {
  out.clear();
  stringstream ss(s);
  string w;
  while(ss >> w)
    out.push_back(w);
}

string post(string root, stack<string> &st) {
  if(st.empty()) return "";
  string curr = st.top();
  st.pop();

  string tt = post(root, st);
  tt.append("/");
  tt.append(curr);

  st.push(curr);
  return tt;
}

vector<string> get_leaf(string root, stack<string> st) {
  string tt = timestamp_now();

  string root1 = root;
  root1.append(post(root, st));
  string cmd = "svn ls ";
  cmd.append(root1);
  cmd.append(" > ");
  cmd.append(tt);
  system(cmd.c_str());

  vector<string> tmps;
  ifstream fr(tt.c_str());
  if(!fr) cout << "error" << endl;
  else {
    string line;
    while(!fr.eof()) {
      getline(fr, line);
      replace_all(line, "/", "");
      replace_all(line, " ", "");
      replace_all(line, "\t", "");
      if(!line.empty() && (st.empty() || st.top() != line))
        tmps.push_back(line);
    }
    fr.close();
  }

  string cmd_1 = "rm ";
  cmd_1.append(tt);
  system(cmd_1.c_str());

  return tmps;
}

string post_local(string root_local, stack<string> &st_local) {
  if(st_local.empty()) return "";
  string curr = st_local.top();
  st_local.pop();

  string tt = post_local(root_local, st_local);
  tt.append("/");
  tt.append(curr);

  st_local.push(curr);
  return tt;
}

vector<string> get_files(string dir1, stack<string> st_local) {
  string dir = dir1;
  dir.append(post_local(dir1, st_local));

  DIR *dp;
  struct dirent *dirp;
  if((dp = opendir(dir.c_str())) == NULL) {
    return vector<string>();
  }

  vector<string> files;
  while((dirp = readdir(dp)) != NULL) {
    string str = string(dirp->d_name);
    if(str != ".." && str != ".")
      if(!(st_local.empty() && str == ".svn")) {
        replace_all(str, " ", "");
        replace_all(str, "\t", "");
        files.push_back(str);
      }
  }
  closedir(dp);
  return files;
}

void dfs(string root, stack<string> &st, string root_local) {
  vector<string> tmps = get_leaf(root, st);
  if(tmps.size() == 0) return;

  vector<string> tmps_1 = get_files(root_local, st);

  for(int i = 0; i < tmps.size(); i++) {
    st.push(tmps[i]);
    dfs(root, st, root_local);

    bool ok = 0;
    for(int j = 0; j < tmps_1.size(); j++) {
      if(tmps[i] == tmps_1[j]) {
        ok = 1;
        break;
      }
    }

    if(!ok) {
      string cmd = "svn rm -m \"\" ";
      cmd.append(root);
      cmd.append(post(root, st));
      system(cmd.c_str());
    }
    st.pop();
  }
}

void dfs_local(string root_local, stack<string> &st_local, string root) {
  string tt_sym = root_local + post_local(root_local, st_local);
  if(is_sym_lnk(tt_sym)) return;

  vector<string> tmps = get_files(root_local, st_local);
  if(tmps.size() == 0) return;

  vector<string> tmps_1 = get_leaf(root, st_local);

  for(int i = 0; i < tmps.size(); i++) {
    bool ok = 0;
    for(int j = 0; j < tmps_1.size(); j++) {
      if(tmps_1[j] == tmps[i]) {
        ok = 1;
        break;
      }
    }
    if(!ok) {
      string cmd = "svn add --depth=empty ";
      cmd.append(root_local);
      cmd.append(post_local(root_local, st_local));
      cmd.append("/");
      cmd.append(tmps[i]);
      system(cmd.c_str());

      string cmd1 = "svn ci -m \"\" ";
      cmd1.append(root_local);
      cmd1.append(post_local(root_local, st_local));
      cmd1.append("/");
      cmd1.append(tmps[i]);
      system(cmd1.c_str());
    }
  }

  for(int i = 0; i < tmps.size(); i++) {
    st_local.push(tmps[i]);
    dfs_local(root_local, st_local, root);

    string cmd2 = "svn ci -m \"\" ";
    cmd2.append(root_local);
    cmd2.append(post_local(root_local, st_local));
    system(cmd2.c_str());
    st_local.pop();
  }
}

int main(int argc, char *argv[]) {
  cin.tie(0);
  ios::sync_with_stdio(0);

  if(argv[1] == NULL) return 0;
  string root_local_1 = argv[1];

  string tt = timestamp_now();
  string cmd1 = "svn info ";
  cmd1.append(root_local_1.c_str());
  cmd1.append(" > ");
  cmd1.append(tt);
  system(cmd1.c_str());

  vector<string> lines;
  ifstream fr(tt.c_str());
  if(!fr) cout << "error" << endl;
  else {
    string line;
    while(!fr.eof()) {
      getline(fr, line);
      lines.push_back(line);
    }
    fr.close();
  }

  for(int i = 0; i < lines.size(); i++)
    if(lines[i].find("svn: E") != string::npos)
      return 0;

  string working_copy_root_path;
  string url;
  for(int i = 0; i < lines.size(); i++) {
    if(lines[i].find("Working Copy Root Path: ") == 0)
      working_copy_root_path = lines[i].substr(24);
    if(lines[i].find("URL: ") == 0)
      url = lines[i].substr(5);
  }

  string root = url;
  string root_local = working_copy_root_path;

  string cmd2 = "rm ";
  cmd2.append(tt);
  system(cmd2.c_str());

  stack<string> st;
  stack<string> st_local;

  dfs_local(root_local, st_local, root);
  dfs(root, st, root_local);

  string cmd = "svn up ";
  cmd.append(root_local);
  system(cmd.c_str());

  return 0;
}
