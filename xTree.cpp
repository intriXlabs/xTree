#include <iostream>
#include <string>
#include <cmath>
#include <vector>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>

#elif defined(__linux__) || defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#include <sys/ioctl.h>

#else
    #error "Unsupported platform"
#endif

// explaination
/*

imagine a box a big box having everything
- you take what you want
- other things remain there
- your hands never get full if you take only needed stuff
- your hand full if you try fetch everything

it's what i did - took a framebuffer for everythying, and taking out what needed to render at a time.
so a single buffer become
- bg
- tree
- led

all of them takes data from the framebuffer and render it to the screen, but only what is needed at that time.
later they follow a single state machine - few things change, other don't change. simple as that

*/

class xTree{

private:
// int coz stdInt have to become int for calculation and it's waste of computer and memory so int is better for this case
    struct cell {
        int fgRed;
        int fgGreen;
        int fgBlue;

        int bgRed;
        int bgGreen;
        int bgBlue;

        std::string content;
    };

private:
    int terminalRows;
    int terminalCols;
    cell* framebuffer;

private:
    bool fetchTerminalDimensions() {
        int tempRows = 0;
        int tempCols = 0;

        #if defined(__linux__) || defined(__APPLE__)
        try {
            struct winsize ws {};

            if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1)
                throw std::runtime_error("Terminal dimension extraction failed.");

            if (ws.ws_row == 0 || ws.ws_col == 0)
                throw std::runtime_error("Invalid terminal dimensions.");

            tempRows = ws.ws_row;
            tempCols = ws.ws_col;
        }
        catch (const std::exception& e) {
            std::cerr << "[Treyonic] " << e.what() << "\n";
            return false;
        }

        #elif defined(_WIN32)
        try {
            HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);

            CONSOLE_SCREEN_BUFFER_INFO ws{};

            if (console == INVALID_HANDLE_VALUE ||
                console == nullptr ||
                !GetConsoleScreenBufferInfo(console, &ws)) {
                throw std::runtime_error("Terminal dimension extraction failed.");
            }

            tempRows = ws.srWindow.Bottom - ws.srWindow.Top + 1;
            tempCols = ws.srWindow.Right - ws.srWindow.Left + 1;

            if (tempRows == 0 || tempCols == 0)
                throw std::runtime_error("Invalid terminal dimensions.");
        }
        catch (const std::exception& e) {
            std::cerr << "[Treyonic] " << e.what() << "\n";
            return false;
        }

        #else
            std::cerr << "[Treyonic] Warning: Terminal dimension extraction not supported on this platform.\n";
            return false;
        #endif

        terminalRows = tempRows;
        terminalCols = tempCols;
        return true;
    }

private:
    void convertHexToRGB(const std::string& hexCode, int& r, int& g, int& b) {
        if (hexCode.length() != 7 || hexCode[0] != '#') {
            throw std::invalid_argument("Invalid hex color code format. Expected format: #RRGGBB");
        }

        try {
            r = std::stoi(hexCode.substr(1, 2), nullptr, 16);
            g = std::stoi(hexCode.substr(3, 2), nullptr, 16);
            b = std::stoi(hexCode.substr(5, 2), nullptr, 16);
        }
        catch (const std::exception&) {
            throw std::invalid_argument("Invalid hex color code format. Expected format: #RRGGBB");
        }
    }

private: // background rendering functions
    void fillBg(int r, int g, int b) {
        for (int i = 0; i < terminalRows * terminalCols; i++) {
            framebuffer[i].bgRed = r;
            framebuffer[i].bgGreen = g;
            framebuffer[i].bgBlue = b;
        }
    }

    void renderBg() {
        for (int row = 0; row < terminalRows; row++) {
            std::cout << "\033[" << row + 1 << ";1H";

            for (int col = 0; col < terminalCols; col++) {
                int i = row * terminalCols + col;

                std::cout << "\033[48;2;"
                        << framebuffer[i].bgRed << ";"
                        << framebuffer[i].bgGreen << ";"
                        << framebuffer[i].bgBlue << "m ";
            }
        }

        std::cout << "\033[0m" << std::flush;
    }

private: // tree rendering functions
    void drawTree(){ // it's complext but just know it draws fg and content into cell of buffer so later they can be rendered to terminal

        int x,y,t,start,end;
        float center,v,width,half,dist,alpha;
        unsigned int hash;
        cell *c;
        int push;

        const char *symbols=".,:;+=*#";
        if(terminalRows<8 || terminalCols<8) return;
        center=(terminalCols-1)*0.5f;

        int top=terminalRows/5;
        int height=terminalRows-top;

        for(t=0;t<7;t++){
            start=top+(height*t)/8;
            end=(t==6)?terminalRows-1:
                top+(height*(t+2))/8;
            width=terminalCols*(0.09f+0.035f*t);

            for(y=start;y<=end;y++){
                v=(float)(y-start)/(end-start);
                half=width*v;
                for(x=0;x<terminalCols;x++){
                    dist=fabsf(x-center);
                    if(dist>half || half<1.0f) continue;
                    c=&framebuffer[y*terminalCols+x];
                    hash=(unsigned int)(
                        x*73856093u ^ y*19349663u
                    );
                    // sqrt curve: whiteness spreads across the middle
                    // instead of being a tiny spike at center
                    alpha = sqrtf(1.0f - dist/half);
                    push = (int)(alpha * 200.0f);
                    c->fgRed   = (uint8_t)(c->bgRed   + push > 255 ? 255 : c->bgRed   + push);
                    c->fgGreen = (uint8_t)(c->bgGreen + push > 255 ? 255 : c->bgGreen + push);
                    c->fgBlue  = (uint8_t)(c->bgBlue  + push > 255 ? 255 : c->bgBlue  + push);
                    c->content=symbols[hash%8];
                }
            }
        }
    }

    void renderTree(){
        std::string out;
        char buf[64];

        int x,y;
        int fr=-1,fg=-1,fb=-1;
        int br=-1,bg=-1,bb=-1;

        cell *c;

        for(y=0;y<terminalRows;y++){
            x=0;
            while(x<terminalCols){
                c=&framebuffer[y*terminalCols+x];

                if(c->content.empty()){
                    x++;
                    continue;
                }

                snprintf(buf,sizeof(buf),"\033[%d;%dH",y+1,x+1);
                out+=buf;

                fr=fg=fb=br=bg=bb=-1;

                while(x<terminalCols){
                    c=&framebuffer[y*terminalCols+x];

                    if(c->content.empty()) break;
                    if(br!=c->bgRed || bg!=c->bgGreen || bb!=c->bgBlue){

                        br=c->bgRed;
                        bg=c->bgGreen;
                        bb=c->bgBlue;

                        snprintf(buf,sizeof(buf),
                            "\033[48;2;%d;%d;%dm",br,bg,bb);

                        out+=buf;
                    }
                    if(fr!=c->fgRed || fg!=c->fgGreen || fb!=c->fgBlue){

                        fr=c->fgRed;
                        fg=c->fgGreen;
                        fb=c->fgBlue;

                        snprintf(buf,sizeof(buf),
                            "\033[38;2;%d;%d;%dm",fr,fg,fb);

                        out+=buf;
                    }
                    out+=c->content;
                    x++;
                }
            }
        }

        out+="\033[0m";
        size_t sent=0;
        while(sent<out.size()){

            ssize_t n=write(STDOUT_FILENO,
                out.data()+sent,out.size()-sent);
            if(n<0){
                if(errno==EINTR) continue;
                return;
            }
            if(n==0) return;
            sent+=n;
        }
    }

private:
    struct led{
        std::string symbol = "O";

        int row;
        int col;

        uint8_t fgRed   = 255;
        uint8_t fgGreen = 255;
        uint8_t fgBlue  = 255;
    };

    std::vector<led> leds;

    void drawLed(led& l){

        int x,y,dx,dy,n;
        float dist,strength,r,g,b;
        char out[128];
        cell *c;

        for(dy=-5;dy<=5;dy++){
            for(dx=-5;dx<=5;dx++){

                dist=sqrtf((float)(dx*dx+dy*dy));

                if(dist>5.0f) continue;

                x=l.col+dx;
                y=l.row+dy;

                if(x<0 || x>=terminalCols || y<0 || y>=terminalRows)
                    continue;

                c=&framebuffer[y*terminalCols+x];

                if(c->content.empty()) continue;

                // Continuous 100% to 0% radial blend
                strength=1.0f-(dist/5.0f);

                r=c->fgRed*(1.0f-strength)+l.fgRed*strength;
                g=c->fgGreen*(1.0f-strength)+l.fgGreen*strength;
                b=c->fgBlue*(1.0f-strength)+l.fgBlue*strength;

                const std::string &symbol=
                    (dx==0 && dy==0)?l.symbol:c->content;

                n=snprintf(out,sizeof(out),
                    "\033[%d;%dH"
                    "\033[48;2;%d;%d;%dm"
                    "\033[38;2;%d;%d;%dm%s",
                    y+1,x+1,
                    c->bgRed,c->bgGreen,c->bgBlue,
                    (int)r,(int)g,(int)b,
                    symbol.c_str()
                );

                size_t sent=0;

                while(sent<(size_t)n){

                    ssize_t written=write(
                        STDOUT_FILENO,out+sent,n-sent
                    );

                    if(written<0){
                        if(errno==EINTR) continue;
                        return;
                    }

                    if(written==0) return;

                    sent+=written;
                }
            }
        }
    }

    void drawLeds(){
        for(auto &l:leds){
            drawLed(l);
        }
    }

    void addLed(int row,int col, std::string hexColor="#ff0000"){
        if(row<0 || row>=terminalRows) return;
        if(col<0 || col>=terminalCols) return;
        if(hexColor.size()!=7 || hexColor[0]!='#') return;
        uint8_t r = std::stoi(hexColor.substr(1,2), nullptr, 16);
        uint8_t g = std::stoi(hexColor.substr(3,2), nullptr, 16);
        uint8_t b = std::stoi(hexColor.substr(5,2), nullptr, 16);
        leds.push_back({ "O", row, col, r, g, b });
    }

    void clearLeds(){
        leds.clear();
    }

private:
    void removeAllColorNow() {
        std::cout << "\033[0m" << std::flush;
    }

    void moveCursorToBottomWithNewline() {
        std::cout << "\033[" << terminalRows << ";1H" << std::endl;
    }

public:
    xTree(){
        // taking dimension of current terminal window
        fetchTerminalDimensions();
        // creating the framebuffer with the size of terminal window
        framebuffer = new cell[terminalRows * terminalCols];
        // filling a solid background color to the framebuffer
        fillBg(0,0,0); // Default background color is black
        // rendering the background to the terminal
        renderBg();
        // drawing the tree into the framebuffer
        drawTree();
        // rendering the tree to the terminal
        renderTree();

        // so drewLed only draw leds to the framebuffer but drawLeds draws them to the terminal directly, so they can be animated without redrawing the tree
        // i explain again okay - drawLed draw one LED and render it, drawLeds draws all the Led that is inside the freaking vector
        addLed(terminalRows/2, terminalCols/2, "#ff0000"); // Adding a red LED at the center of the terminal
        addLed(terminalRows/2 + 2, terminalCols/2 + 5, "#00ff00"); // Adding a green LED slightly below and to the right of the center
        addLed(terminalRows/2 - 3, terminalCols/2 - 4, "#0000ff"); // Adding a blue LED slightly above and to the left of the center
        drawLeds(); // Drawing all the LEDs to the terminal
        clearLeds(); // Clearing the LED vector after drawing to avoid re-drawing them in subsequent frames
        // done
        removeAllColorNow(); // Reset terminal colors to default to avoid affecting subsequent terminal output
        moveCursorToBottomWithNewline(); // Move the cursor to the bottom of the terminal with a newline to avoid overwriting the tree and LEDs
    }

    void addLedAtPosition(int row, int col, const std::string& hexColor) {
        addLed(row, col, hexColor);
        drawLeds();
        clearLeds();
    }

    void clearAllLeds() {
        clearLeds();
        render(); // Re-render the tree without any LEDs
    }

    void render() {
        // clearing whole terminal and goes to top left corner
        std::cout << "\033[2J\033[H" << std::flush;
        renderBg();
        renderTree();
        drawLeds();
    }

};