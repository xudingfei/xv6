#include <iostream>
#include <string>    
    int minimumRecolors(std::string blocks, int k) {
        int count_w = 0;
        for (int i = 0; i < k; i++) {
            if (blocks[i] == 'w') {
                count_w++;
            }
        }
        int ans = count_w;
        for (int i = k; i < blocks.size(); i++) {
            if (blocks[i] == 'w') {
                count_w++;
            }
            if (blocks[i-k] == 'w') {
                count_w--;
            }
            ans = std::min(count_w, ans);
        }
        return ans;

    }