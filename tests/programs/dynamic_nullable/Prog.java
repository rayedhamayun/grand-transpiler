public class Prog {
    static boolean hasBest = false;
    static int best = 0;

    static void consider(int value) {
        if (!hasBest || value > best) {
            best = value;
            hasBest = true;
        }
    }

    static String describe(boolean found, int value) {
        if (!found) {
            return "nothing";
        }
        return "found " + value;
    }

    public static void run() {
        System.out.println(describe(hasBest, best));
        consider(3);
        consider(9);
        consider(4);
        System.out.println(describe(hasBest, best));
        System.out.println(best + 1);

        String note = "";
        if (note.equals("")) {
            System.out.println("no note yet");
        }
        note = "ready";
        System.out.println(note + "!");

        System.out.println("still empty");
    }
}
