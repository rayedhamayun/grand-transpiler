public class Prog {
    static Object best = null;

    static void consider(int value) {
        if (best == null || value > (Integer) best) {
            best = value;
        }
    }

    static String describe(Object found) {
        if (found == null) {
            return "nothing";
        }
        return "found " + found;
    }

    public static void run() {
        System.out.println(describe(best));
        consider(3);
        consider(9);
        consider(4);
        System.out.println(describe(best));
        System.out.println((Integer) best + 1);

        Object note = null;
        if (note == null) {
            System.out.println("no note yet");
        }
        note = "ready";
        System.out.println(note + "!");

        Object empty = null;
        if (empty == null) {
            System.out.println("still empty");
        }
    }
}
