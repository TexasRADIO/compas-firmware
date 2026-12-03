#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../board/board.h"

static uint8_t input[160], output[160];
static uint32_t input_length, output_length;
static unsigned input_ready, consumed, submitted;
static BoardCommand last_command;
static BoardView view;
static uint8_t effects[FX_PARAMS];

static int ota_wire_send(const uint8_t *bytes, uint32_t length)
{
    assert(length <= sizeof output);
    memcpy(output, bytes, length); output_length = length; return 0;
}
static int ota_frame_get(const uint8_t **bytes, uint32_t *length)
{
    if (!input_ready) return 0;
    *bytes = input; *length = input_length; return 1;
}
static void ota_frame_done(void) { input_ready = 0; consumed++; }

BoardView board_view(unsigned role) { (void)role; return view; }
void board_fx_view(uint8_t out[FX_PARAMS]) { memcpy(out, effects, FX_PARAMS); }
unsigned board_submit(BoardCommand command)
{ last_command = command; submitted++; return CP_OK; }
uint32_t cp_status(uint32_t key) { return key == CP_PHRASE ? 7u : key == CP_MUTES ? view.muted : 0u; }
#ifdef COMPAS_CPS7
#include "../board/panel.h"
static Panel panel;
void panel_conductor(const Panel *p,BoardView v,uint8_t out[PANEL_CONDUCTOR_BYTES])
{
    (void)p;(void)v;
    const uint8_t state[18]={1,2,12,8,2,7,8,1,3,1,14,1,47,48,1,3,0,37};
    memcpy(out,state,sizeof state);
}
#endif

#include "../board/editor.inc"

static void request(uint8_t type, uint16_t seq, const uint8_t *payload, unsigned length)
{
    const uint8_t prefix[] = {BB_ED_MFR_0, BB_ED_MFR_1, BB_ED_MFR_2, BB_ED_DEVICE, BB_ED_FAMILY};
    memcpy(input, prefix, sizeof prefix);
    input[5] = type; input[6] = (uint8_t)(seq >> 7); input[7] = (uint8_t)(seq & 127u);
    if (length) memcpy(input + 8, payload, length);
    input_length = 8u + length; input_ready = 1; output_length = 0;
    compas_editor_service();
}
static uint8_t reply_type(void)
{
    assert(output_length >= 10u && output[0] == 0xF0u && output[output_length - 1] == 0xF7u);
    return output[6];
}

int main(void)
{
    view.bpm = 120; view.feel = 54; view.study = 3; view.section = 1; view.pending = 3;
    view.position = 9; view.levels[0] = 81; view.levels[5] = 76;
    effects[FX_TIEMPO] = 2; effects[FX_REPITE] = 35;
    compas_editor_init();

    const uint8_t hello[] = {BB_ED_PROTOCOL_VERSION};
    request(BB_ED_MSG_HELLO, 1, hello, sizeof hello);
    assert(reply_type() == BB_ED_MSG_HELLO_REPLY && output[10] == BB_ED_PRODUCT_COMPAS);
    assert(output[11] == 0u && output[12] == 13u);
    assert(((unsigned)output[20]*128u+output[21]) == BOARD_GROOVE_PRESETS);
    assert(ed_map(0x10u,0,ED_FIELD_GROOVE,BOARD_GROOVE_PRESETS-1u));
    assert(editor.staged.command == BOARD_GROOVE_CUE && editor.staged.a == 37u);
    assert(!ed_map(0x10u,0,ED_FIELD_GROOVE,BOARD_GROOVE_PRESETS));
    assert(ed_map(7u,0,ED_FIELD_BPM,1800u));
    assert(!ed_map(7u,0,ED_FIELD_BPM,1810u));
    /* Snapshot timing must represent a full compound-meter phrase. */
    view.position=47;
    EditorSnapshot snap;
    assert(ed_snapshot(&snap) && snap.length<=sizeof snap.bytes);
    assert(snap.length==42);
    assert(snap.bytes[17]==0u && snap.bytes[18]==47u);

    request(BB_ED_MSG_SNAPSHOT_BEGIN, 2, 0, 0);
    /* The second immediate send is SNAPSHOT_END; both messages were formed and
     * the last one reached the test wire without consuming updater traffic. */
    assert(reply_type() == BB_ED_MSG_SNAPSHOT_END);

    const uint8_t begin[] = {0, 0, 0, 1, 7, 0, 9};
    request(BB_ED_MSG_TX_BEGIN, 3, begin, sizeof begin);
    assert(reply_type() == BB_ED_MSG_ACK);
    const uint8_t set_bpm[] = {7, 0, 0x20, 0x01, 9, 48}; /* field 0x1001, value 1200 */
    request(BB_ED_MSG_SET, 4, set_bpm, sizeof set_bpm);
    assert(reply_type() == BB_ED_MSG_APPLIED);
    const uint8_t commit[] = {0, 9};
    request(BB_ED_MSG_TX_COMMIT, 5, commit, sizeof commit);
    assert(reply_type() == BB_ED_MSG_ACK && submitted == 1u);
    assert(last_command.command == CP_BPM && last_command.a == 120u);

    request(BB_ED_MSG_PLAY, 6, 0, 0);
    assert(reply_type() == BB_ED_MSG_ACK && last_command.command == CP_START);

    /* A non-editor frame remains available to ota_service(). */
    input[4] = 0x7Fu; input_length = 6; input_ready = 1;
    unsigned before = consumed; compas_editor_service();
    assert(input_ready && consumed == before);
#ifdef COMPAS_CPS7
    const uint8_t semantic[]={BB_ED_PROTOCOL_VERSION,1};
    request(BB_ED_MSG_HELLO,10,semantic,sizeof semantic);
    assert(reply_type()==BB_ED_MSG_HELLO_REPLY && output[12]==14);
    assert(ed_snapshot(&snap) && snap.length==63 && snap.bytes[42]==0x13 && snap.bytes[44]==18);
    assert(snap.bytes[45]==1 && snap.bytes[47]==12 && snap.bytes[48]==8);
    uint8_t packed[76];assert(ed_pack7(snap.bytes,snap.length,packed,sizeof packed)==72);
    assert(!ed_map(0x13,0,0x1001,1200)); /* semantic state is read-only */
    const uint8_t bad_hello[]={BB_ED_PROTOCOL_VERSION,2};
    request(BB_ED_MSG_HELLO,11,bad_hello,sizeof bad_hello);
    assert(reply_type()==BB_ED_MSG_REJECT && editor.semantic);
    uint8_t current_begin[]={0,0,0,(uint8_t)editor.revision,7,0,10};
    request(BB_ED_MSG_TX_BEGIN,12,current_begin,sizeof current_begin);
    assert(reply_type()==BB_ED_MSG_ACK);
    request(BB_ED_MSG_SET,13,set_bpm,sizeof set_bpm);
    assert(reply_type()==BB_ED_MSG_APPLIED);
    unsigned sent=submitted;
    view.feel=70; /* real panel changed an editable value after TX_BEGIN */
    const uint8_t commit10[]={0,10};
    request(BB_ED_MSG_TX_COMMIT,14,commit10,sizeof commit10);
    assert(reply_type()==BB_ED_MSG_CONFLICT && submitted==sent && !editor.tx_open);
    request(BB_ED_MSG_TX_BEGIN,15,current_begin,sizeof current_begin);
    assert(reply_type()==BB_ED_MSG_CONFLICT); /* stale revision */
    current_begin[3]=(uint8_t)editor.revision;
    request(BB_ED_MSG_TX_BEGIN,16,current_begin,sizeof current_begin);
    assert(reply_type()==BB_ED_MSG_ACK);
    request(BB_ED_MSG_SET,17,set_bpm,sizeof set_bpm);
    view.position++; /* animation alone must not invalidate an edit */
    request(BB_ED_MSG_TX_COMMIT,18,commit10,sizeof commit10);
    assert(reply_type()==BB_ED_MSG_ACK && submitted==sent+1);
    current_begin[3]=(uint8_t)editor.revision;
    request(BB_ED_MSG_TX_BEGIN,19,current_begin,sizeof current_begin);
    request(BB_ED_MSG_SET,20,set_bpm,sizeof set_bpm);
    assert(editor.tx_open && editor.staged_valid);
    request(BB_ED_MSG_HELLO,21,semantic,sizeof semantic);
    assert(!editor.tx_open && !editor.staged_valid);
    request(BB_ED_MSG_TX_COMMIT,22,commit10,sizeof commit10);
    assert(reply_type()==BB_ED_MSG_REJECT && submitted==sent+1);
    request(BB_ED_MSG_HELLO,23,hello,sizeof hello);
    assert(output[12]==13 && ed_snapshot(&snap) && snap.length==42);
#endif
    /* Malformed requests never enqueue an edit or steal a transaction. */
    unsigned unchanged=submitted;
    const uint8_t zero_begin[]={0,0,0,0,7,0,9};
    uint8_t bad_set[]={7,1,0x20,0x01,9,48,0};
    compas_editor_tick(100,1);
    request(BB_ED_MSG_TX_BEGIN,30,zero_begin,sizeof zero_begin);
    assert(reply_type()==BB_ED_MSG_ACK);
    request(BB_ED_MSG_SET,31,bad_set,6);
    assert(reply_type()==BB_ED_MSG_REJECT && !editor.staged_valid);
    bad_set[1]=0;
    request(BB_ED_MSG_SET,32,bad_set,7);
    assert(reply_type()==BB_ED_MSG_REJECT && !editor.staged_valid);
    bad_set[5]|=128;
    request(BB_ED_MSG_SET,33,bad_set,6);
    assert(reply_type()==BB_ED_MSG_REJECT && !editor.staged_valid);
    request(BB_ED_MSG_SET,34,set_bpm,sizeof set_bpm);
    assert(reply_type()==BB_ED_MSG_APPLIED);
    compas_editor_tick(5100,1);
    request(BB_ED_MSG_TX_COMMIT,35,commit,sizeof commit);
    assert(reply_type()==BB_ED_MSG_REJECT && submitted==unchanged);
    request(BB_ED_MSG_TX_BEGIN,36,zero_begin,sizeof zero_begin);
    request(BB_ED_MSG_SET,37,set_bpm,sizeof set_bpm);
    compas_editor_tick(5101,0);
    request(BB_ED_MSG_TX_COMMIT,38,commit,sizeof commit);
    assert(reply_type()==BB_ED_MSG_REJECT && submitted==unchanged && !editor.connected);
    request(BB_ED_MSG_HELLO,39,hello,sizeof hello);
    request(BB_ED_MSG_TX_BEGIN,40,zero_begin,sizeof zero_begin);
    request(BB_ED_MSG_SET,41,set_bpm,sizeof set_bpm);
    request(BB_ED_MSG_HELLO,42,hello,sizeof hello);
    assert(!editor.tx_open && !editor.staged_valid);
    request(BB_ED_MSG_PLAY,43,commit,sizeof commit);
    assert(reply_type()==BB_ED_MSG_REJECT && submitted==unchanged);
    /* Actual shared Editor browser wire shapes (session module e25af3d). */
    const uint8_t scope[]={0};
    request(BB_ED_MSG_SNAPSHOT_BEGIN,44,scope,sizeof scope);
    assert(reply_type()==BB_ED_MSG_SNAPSHOT_END);
    request(BB_ED_MSG_TX_BEGIN,45,zero_begin,sizeof zero_begin);
    const uint8_t other_tx[]={0,10};
    request(BB_ED_MSG_TX_ABORT,46,other_tx,sizeof other_tx);
    assert(reply_type()==BB_ED_MSG_REJECT && editor.tx_open);
    request(BB_ED_MSG_TX_ABORT,47,commit,sizeof commit);
    assert(reply_type()==BB_ED_MSG_ACK && !editor.tx_open);
    request(BB_ED_MSG_SETTLE,48,commit,sizeof commit);
    assert(reply_type()==BB_ED_MSG_SETTLE_REPLY);
    return 0;
}
