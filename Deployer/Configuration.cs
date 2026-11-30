using System.Runtime.Serialization;

namespace ARL
{
    [DataContract]
    public class Configuration
    {
        [DataMember]
        public string DeployerKey { get; set; }
        [DataMember]
        public string BuildDirectory { get; set; }
        [DataMember]
        public string ClientDirectory { get; set; }
        [DataMember]
        public string BuildSelectionFormat { get; set; }

    }
}
