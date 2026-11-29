public class Prog {
    static String status = "0";

    static String describe() {
        return "status " + status;
    }

    public static void run() {
        System.out.println(describe());
        status = "ready";
        System.out.println(describe());
        status = "" + 3;
        System.out.println(describe());
    }
}
