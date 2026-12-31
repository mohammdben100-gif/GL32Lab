#include "probe_data.hpp"
#include "probe_images.hpp"
#include "probe_draw.hpp"
#include "probe_samples.hpp"
#include "probe_timing.hpp"
#include "probe_extra.hpp"
static void more(Window& w,bool measure){
    attribs();buffers();syncTest();uniformTest();texelTest();images();supersample();extras();
    if(measure)timing();
    paired(measure);
    baseDraws();present(w);negativeTest(w);
}
