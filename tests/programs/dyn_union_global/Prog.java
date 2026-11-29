public class Prog {
    static Object status = 0;

    static void setStatus(Object value) {
        status = value;
    }

    static String describe() {
        return "status " + status;
    }

    public static void run() {
        System.out.println(describe());
        setStatus("ready");
        System.out.println(describe());
        setStatus(3);
        System.out.println(describe());
    }
}
