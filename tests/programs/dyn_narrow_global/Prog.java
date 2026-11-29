public class Prog {
    static Object setting = 10;

    static String effective() {
        if (setting instanceof Integer) {
            return "level " + ((Integer) setting + 1);
        }
        return "disabled";
    }

    public static void run() {
        System.out.println(effective());
        setting = false;
        System.out.println(effective());
    }
}
